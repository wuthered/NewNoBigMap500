#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "Claude428.h"
#include <conio.h>
//#include "kernel.cu"

#include <algorithm>
#include <windows.h>  // FindFirstFile/FindNextFile

// ---- Checkpoint header ----
#define CHECKPOINT_MAGIC   0x45324348u   // "E2CH" as a sanity check
#define CHECKPOINT_VERSION 1

struct CheckpointHeader {
    uint32_t magic;
    uint32_t version;
    int      numInstances;
    size_t   sizeofBoardState;
    size_t   sizeofSAState;
    size_t   hpvpBytes;        // size of each of horizontal_pairs/vertical_pairs, for sanity checking
    long     chunk;
    double   bestScoreOverall;
};

//// Builds a checkpoint filename from a chunk number
//std::string checkpointFilename(long chunk) {
//    char buf[64];
//    snprintf(buf, sizeof(buf), "checkpoint_%08ld.dat", chunk);
//    return std::string(buf);
//}

bool safeRename(const std::string& tmpPath, const std::string& finalPath) {
    if (remove(finalPath.c_str()) != 0) {
        if (errno != ENOENT) {  // ENOENT = "didn't exist", which is fine on the very first save
            fprintf(stderr, "safeRename: could not remove existing %s (errno=%d)\n", finalPath.c_str(), errno);
        }
    }

    if (rename(tmpPath.c_str(), finalPath.c_str()) != 0) {
        fprintf(stderr, "safeRename: rename %s -> %s failed (errno=%d: %s)\n",
            tmpPath.c_str(), finalPath.c_str(), errno, strerror(errno));
        return false;
    }
    return true;
}

// ---- Save: copy device arrays to host, write to disk ----
// Adjust BoardState/SAState to your real type names.
bool saveCheckpoint(const char* path,
    long chunk,
    int numInstances,
    BoardState* d_states,
    BoardState* d_best_states,
    int* d_best_scores,
    SAState* d_sa_states,
    uint8_t* d_horizontal_pairs,
    uint8_t* d_vertical_pairs)
{
    size_t hpvpBytes = 240 * numInstances * sizeof(uint8_t);

    std::vector<BoardState> h_states(numInstances);
    std::vector<BoardState> h_best_states(numInstances);
    std::vector<int>        h_best_scores(numInstances);
    std::vector<SAState>    h_sa_states(numInstances);
    std::vector<uint8_t>    h_horizontal_pairs(240 * numInstances);
    std::vector<uint8_t>    h_vertical_pairs(240 * numInstances);

    cudaError_t err;
    err = cudaMemcpy(h_states.data(), d_states, numInstances * sizeof(BoardState), cudaMemcpyDeviceToHost);
    if (err != cudaSuccess) { fprintf(stderr, "checkpoint: cudaMemcpy d_states failed: %s\n", cudaGetErrorString(err)); return false; }

    err = cudaMemcpy(h_best_states.data(), d_best_states, numInstances * sizeof(BoardState), cudaMemcpyDeviceToHost);
    if (err != cudaSuccess) { fprintf(stderr, "checkpoint: cudaMemcpy d_best_states failed: %s\n", cudaGetErrorString(err)); return false; }

    err = cudaMemcpy(h_best_scores.data(), d_best_scores, numInstances * sizeof(int), cudaMemcpyDeviceToHost);
    if (err != cudaSuccess) { fprintf(stderr, "checkpoint: cudaMemcpy d_best_scores failed: %s\n", cudaGetErrorString(err)); return false; }

    err = cudaMemcpy(h_sa_states.data(), d_sa_states, numInstances * sizeof(SAState), cudaMemcpyDeviceToHost);
    if (err != cudaSuccess) { fprintf(stderr, "checkpoint: cudaMemcpy d_sa_states failed: %s\n", cudaGetErrorString(err)); return false; }

    err = cudaMemcpy(h_horizontal_pairs.data(), d_horizontal_pairs, hpvpBytes, cudaMemcpyDeviceToHost);
    if (err != cudaSuccess) { fprintf(stderr, "checkpoint: cudaMemcpy d_horizontal_pairs failed: %s\n", cudaGetErrorString(err)); return false; }

    err = cudaMemcpy(h_vertical_pairs.data(), d_vertical_pairs, hpvpBytes, cudaMemcpyDeviceToHost);
    if (err != cudaSuccess) { fprintf(stderr, "checkpoint: cudaMemcpy d_vertical_pairs failed: %s\n", cudaGetErrorString(err)); return false; }

    int bestOverall = h_best_scores[0];
    for (int i = 1; i < numInstances; i++)
        if (h_best_scores[i] > bestOverall) bestOverall = h_best_scores[i];

    CheckpointHeader hdr;
    hdr.magic = CHECKPOINT_MAGIC;
    hdr.version = CHECKPOINT_VERSION;
    hdr.numInstances = numInstances;
    hdr.sizeofBoardState = sizeof(BoardState);
    hdr.sizeofSAState = sizeof(SAState);
    hdr.hpvpBytes = hpvpBytes;
    hdr.chunk = chunk;
    hdr.bestScoreOverall = bestOverall;

    std::string tmpPath = std::string(path) + ".tmp";
    FILE* f = fopen(tmpPath.c_str(), "wb");
    if (!f) { fprintf(stderr, "checkpoint: failed to open %s for writing\n", tmpPath.c_str()); return false; }

    bool ok = true;
    ok &= fwrite(&hdr, sizeof(hdr), 1, f) == 1;
    ok &= fwrite(h_states.data(), sizeof(BoardState), numInstances, f) == (size_t)numInstances;
    ok &= fwrite(h_best_states.data(), sizeof(BoardState), numInstances, f) == (size_t)numInstances;
    ok &= fwrite(h_best_scores.data(), sizeof(int), numInstances, f) == (size_t)numInstances;
    ok &= fwrite(h_sa_states.data(), sizeof(SAState), numInstances, f) == (size_t)numInstances;
    ok &= fwrite(h_horizontal_pairs.data(), sizeof(uint8_t), hpvpBytes, f) == hpvpBytes;
    ok &= fwrite(h_vertical_pairs.data(), sizeof(uint8_t), hpvpBytes, f) == hpvpBytes;
    fclose(f);

    if (!ok) { fprintf(stderr, "checkpoint: write failed, discarding %s\n", tmpPath.c_str()); remove(tmpPath.c_str()); return false; }

    if (!safeRename(tmpPath, path)) return false;

    printf("Checkpoint saved: chunk=%ld, best=%d, path=%s\n", chunk, bestOverall, path);
    return true;
}
// ---- Load: read from disk, copy host arrays to device ----
// Returns the chunk number to resume from, or -1 on failure/no file.
long loadCheckpoint(const char* path,
    int expectedNumInstances,
    BoardState* d_states,
    BoardState* d_best_states,
    int* d_best_scores,
    SAState* d_sa_states,
    uint8_t* d_horizontal_pairs,
    uint8_t* d_vertical_pairs)
{
    FILE* f = fopen(path, "rb");
    if (!f) return -1;

    CheckpointHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1, f) != 1) {
        fprintf(stderr, "checkpoint: failed to read header from %s\n", path);
        fclose(f); return -1;
    }

    if (hdr.magic != CHECKPOINT_MAGIC || hdr.version != CHECKPOINT_VERSION) {
        fprintf(stderr, "checkpoint: bad magic/version in %s\n", path);
        fclose(f); return -1;
    }
    if (hdr.numInstances != expectedNumInstances) {
        fprintf(stderr, "checkpoint: instance count mismatch (file=%d, expected=%d)\n", hdr.numInstances, expectedNumInstances);
        fclose(f); return -1;
    }
    if (hdr.sizeofBoardState != sizeof(BoardState) || hdr.sizeofSAState != sizeof(SAState)) {
        fprintf(stderr, "checkpoint: struct size mismatch - rebuild with different layout, refusing to load\n");
        fclose(f); return -1;
    }
    size_t expectedHpvpBytes = 240 * (size_t)expectedNumInstances * sizeof(uint8_t);
    if (hdr.hpvpBytes != expectedHpvpBytes) {
        fprintf(stderr, "checkpoint: horizontal/vertical_pairs size mismatch (file=%zu, expected=%zu)\n", hdr.hpvpBytes, expectedHpvpBytes);
        fclose(f); return -1;
    }

    std::vector<BoardState> h_states(hdr.numInstances);
    std::vector<BoardState> h_best_states(hdr.numInstances);
    std::vector<int>        h_best_scores(hdr.numInstances);
    std::vector<SAState>    h_sa_states(hdr.numInstances);
    std::vector<uint8_t>    h_horizontal_pairs(hdr.hpvpBytes);
    std::vector<uint8_t>    h_vertical_pairs(hdr.hpvpBytes);

    bool ok = true;
    ok &= fread(h_states.data(), sizeof(BoardState), hdr.numInstances, f) == (size_t)hdr.numInstances;
    ok &= fread(h_best_states.data(), sizeof(BoardState), hdr.numInstances, f) == (size_t)hdr.numInstances;
    ok &= fread(h_best_scores.data(), sizeof(int), hdr.numInstances, f) == (size_t)hdr.numInstances;
    ok &= fread(h_sa_states.data(), sizeof(SAState), hdr.numInstances, f) == (size_t)hdr.numInstances;
    ok &= fread(h_horizontal_pairs.data(), sizeof(uint8_t), hdr.hpvpBytes, f) == hdr.hpvpBytes;
    ok &= fread(h_vertical_pairs.data(), sizeof(uint8_t), hdr.hpvpBytes, f) == hdr.hpvpBytes;
    fclose(f);

    if (!ok) { fprintf(stderr, "checkpoint: truncated/corrupt file %s\n", path); return -1; }

    cudaMemcpy(d_states, h_states.data(), hdr.numInstances * sizeof(BoardState), cudaMemcpyHostToDevice);
    cudaMemcpy(d_best_states, h_best_states.data(), hdr.numInstances * sizeof(BoardState), cudaMemcpyHostToDevice);
    cudaMemcpy(d_best_scores, h_best_scores.data(), hdr.numInstances * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(d_sa_states, h_sa_states.data(), hdr.numInstances * sizeof(SAState), cudaMemcpyHostToDevice);
    cudaMemcpy(d_horizontal_pairs, h_horizontal_pairs.data(), hdr.hpvpBytes, cudaMemcpyHostToDevice);
    cudaMemcpy(d_vertical_pairs, h_vertical_pairs.data(), hdr.hpvpBytes, cudaMemcpyHostToDevice);

    printf("Checkpoint loaded: chunk=%ld, best=%.0f, path=%s\n", hdr.chunk, hdr.bestScoreOverall, path);
    return hdr.chunk;
}


// Reads a full number from the console (not just a single keypress),
// since checkpoint indices/chunks can be multi-digit.
long readNumberFromConsole() {
    std::string input;
    int ch;
    while ((ch = _getch()) != '\r') {  // Enter key
        if (ch == '\b') {  // backspace
            if (!input.empty()) {
                input.pop_back();
                printf("\b \b");  // erase the character visually
            }
            continue;
        }
        if (ch >= '0' && ch <= '9') {
            input += (char)ch;
            putchar(ch);  // echo it back since _getch() doesn't
        }
    }
    printf("\n");
    if (input.empty()) return -1;
    return atol(input.c_str());
}

// Extracts the 240 values belonging to instance `t` from the transposed SoA array,
// into a plain contiguous host buffer h_out[240].
bool extractInstanceSlice(uint8_t* h_out, const uint8_t* d_soa_array, int t, int numInstances) {
    // Source: d_soa_array[i * numInstances + t] for i = 0..239
    // cudaMemcpy2D copies a 2D region: here, 1 byte "wide" per row, 240 rows,
    // with a source stride (pitch) of numInstances bytes between rows.
    cudaError_t err = cudaMemcpy2D(
        h_out,                              // destination (host, contiguous)
        sizeof(uint8_t),                    // destination pitch (contiguous, so just element size)
        d_soa_array + t,                    // source start (instance t's first element)
        numInstances * sizeof(uint8_t),     // source pitch (stride between consecutive i's)
        sizeof(uint8_t),                    // width of each row to copy (1 byte)
        240,                                // number of rows (240 positions)
        cudaMemcpyDeviceToHost
    );
    return err == cudaSuccess;
}