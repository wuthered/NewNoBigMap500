// eternity_gpu.cu

#include "claude428.h"  // your existing header
#include <cuda_runtime.h>
#include <iostream>
#include <conio.h>
#include "Eternity.h"
#include <vector>
#include <Windows.h>
#include <algorithm>

uint16_t* d_idTable = nullptr;
uint8_t* d_horizontal_pairs;  // flattened, size = 240 * NUM_INSTANCES
uint8_t* d_vertical_pairs;    // flattened, size = 240 * NUM_INSTANCES
extern uint16_t idTable[TABLE_BITS];
extern uint8_t horizontal_pairs[240][NUM_INSTANCES];
extern uint8_t vertical_pairs[240][NUM_INSTANCES];
extern uint8_t h_best_hp[240];
extern uint8_t h_best_vp[240];


extern int BigMap[480];
extern uint8_t h_hpTemplate[24][240], h_vpTemplate[24][240];
extern int h_border_edge_index[24];
extern int h_inner_edge_index[24];
extern int h_edge_index[24];
__global__ void sa_kernel_chunk(

    BoardState* states,
    BoardState* best_states,
    int* best_scores,
    SAState* sa_states,    // persistent SA state
    int* terminate,
    //const unsigned int* __restrict__ d_table,
    const uint16_t* __restrict__ d_idTable,
	uint8_t* __restrict__ d_horizontal_pairs,
	uint8_t* __restrict__ d_vertical_pairs,
    int iterations_per_chunk,
    int generation) {

    BoardState dummy_state;


    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= NUM_INSTANCES) return;

    BoardState* state = &states[idx];
    SAState* sa = &sa_states[idx];

    // Check termination
    if (*terminate) return;

    // Skip dead instances

    if (!sa->active) return;
	//if (generation == 0)initialize_state_gpu(d_horizontal_pairs, d_vertical_pairs, idx, state);

    // Restore state from previous chunk
    float temperature = sa->temperature;
    int iterations_without_improvement = sa->iterations_without_improvement;
    int reheating_count = sa->reheating_count;
    int best_energy = sa->best_energy;
    curandState rng = sa->rng;

    SwapState sw;
    int before_energy = evaluate_state_gpu(d_horizontal_pairs, d_vertical_pairs,idx,state, d_idTable);
    // In sa_kernel_chunk, before the iteration loop:
    int cycle = idx % 24;
    int A = d_edge_index[cycle], B = d_border_edge_index[cycle], C = B / 2,
        D = d_inner_edge_index[cycle], E = D - B, F = E / 2, G = A - D, H = G / 2;

    for (int iter = 0; iter < iterations_per_chunk; iter++) {
        swap_edges_gpu(d_horizontal_pairs, d_vertical_pairs, idx, &sw, &rng, 0, A, B, C, D, E, F, G, H);

        int after_energy = evaluate_state_gpu(d_horizontal_pairs, d_vertical_pairs, idx, state, d_idTable);
        int delta_energy = after_energy - before_energy;
        bool accepted = (delta_energy < 0 ||
            curand_uniform(&rng) <
            expf(-(float)delta_energy / temperature));
        if (!accepted)
            swap_edges_gpu(d_horizontal_pairs, d_vertical_pairs, idx, &sw, &rng, 1, A, B, C, D, E, F, G, H);
            
        before_energy = accepted ? after_energy : before_energy; // keep the previous energy if not accepted
        int is_new_best = (after_energy < best_energy);
        //(is_new_best ? best_states[idx] : dummy_state) = *state; // store the state if it's a new best
		if (is_new_best)best_states[idx] = *state;//quite often no new best, so we can avoid the assignment when not needed
        best_energy = is_new_best ? after_energy : best_energy;
        best_scores[idx] = is_new_best ? best_energy : best_scores[idx];
        iterations_without_improvement = is_new_best ? 0 : iterations_without_improvement;
        reheating_count = is_new_best ? 0 : reheating_count;

        // MapFlag transition
        if (state->total_score < 257 &&
            state->MapFlag == 0) {
            state->MapFlag = 1;
            sa->phase2_gen = generation;
        }
        // Cool every ITERATIONS_PER_TEMP steps
        if (iter % ITERATIONS_PER_TEMP == 0) {
            temperature *= COOLING_RATE;
            iterations_without_improvement++;

            // Reheat logic
            if (iterations_without_improvement > 1000) {
                if (reheating_count++ < REHEAT_COUNT) {
					temperature *= 1.7f;//should just slowly raise the temperature
                    iterations_without_improvement = 0;
                    sa->total_reheats++;
                    sa->last_reheat_gen = generation;
                    sa->last_reheat_temp = temperature;

                }
                else {
                    sa->active = 0;  // dead end
                    sa->temperature = temperature;
                    sa->rng = rng;
                    sa->best_energy = 5000;
                    return;
                }
            }
        }
    }

    // Check temperature limit
    if (temperature < MIN_TEMP) {
        sa->active = 0;
        sa->temperature = temperature;
        sa->rng = rng;
        return;
    }

    // Check Chop40 limit
    if (before_energy<CHOP40_LIMIT) {
        sa->active = 0;
        sa->temperature = temperature;
        sa->rng = rng;
        return;
    }

    // Save state for next chunk
    sa->temperature = temperature;
    sa->iterations_without_improvement = iterations_without_improvement;
    sa->reheating_count = reheating_count;
    sa->best_energy = best_energy;
    sa->rng = rng;
}

__global__ void sa_init_kernel(
    BoardState* states,
    SAState* sa_states,
    int* best_scores,
    const uint16_t* __restrict__ d_idTable,
	uint8_t* __restrict__ d_horizontal_pairs,
	uint8_t* __restrict__ d_vertical_pairs,
    unsigned long long seed)
{
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= NUM_INSTANCES) return;

    // Initialise RNG
    curand_init(seed, idx, 0, &sa_states[idx].rng);

    // Initialise SA state
    sa_states[idx].temperature = INITIAL_TEMP;
    sa_states[idx].iterations_without_improvement = 0;
    sa_states[idx].reheating_count = 0;
    sa_states[idx].best_energy = 5000;
    sa_states[idx].active = 1;
    // In sa_init_kernel, add alongside the existing SA state init:
    sa_states[idx].total_reheats = 0;
    sa_states[idx].last_reheat_gen = 0;
    sa_states[idx].last_reheat_temp = 0.0f;
    sa_states[idx].phase2_gen = -1;   // -1 as a sentinel meaning "not yet in phase 2", since 0 is a valid real generation
    // Initial evaluation
    initialize_state_gpu(d_horizontal_pairs, d_vertical_pairs, idx, &states[idx]);
    evaluate_state_gpu(d_horizontal_pairs, d_vertical_pairs, idx, &states[idx], d_idTable);
    best_scores[idx] = states[idx].total_score;
}

__global__ void reinit_kernel(
    BoardState* states,
    SAState* sa_states,
    int* best_scores,
    const uint16_t* __restrict__ d_idTable,
    uint8_t* __restrict__ d_horizontal_pairs,
    uint8_t* __restrict__ d_vertical_pairs,
    unsigned long long seed)
{
    
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= NUM_INSTANCES) return;
    if (sa_states[idx].active) return;  // skip active ones

    // Reinitialise RNG with new seed
    curand_init(seed + idx, idx, 0, &sa_states[idx].rng);

    // Reset SA parameters
    sa_states[idx].temperature = INITIAL_TEMP;
    sa_states[idx].iterations_without_improvement = 0;
    sa_states[idx].reheating_count = 0;
    sa_states[idx].best_energy = 5000;
    sa_states[idx].active = 1;
    // In sa_init_kernel, add alongside the existing SA state init:
    sa_states[idx].total_reheats = 0;
    sa_states[idx].last_reheat_gen = 0;
    sa_states[idx].last_reheat_temp = 0.0f;
    sa_states[idx].phase2_gen = -1;   // -1 as a sentinel meaning "not yet in phase 2", since 0 is a valid real generation
    // Reinitialise board
    initialize_state_gpu(d_horizontal_pairs, d_vertical_pairs, idx, &states[idx]);
    evaluate_state_gpu(d_horizontal_pairs, d_vertical_pairs, idx, &states[idx], d_idTable);
    best_scores[idx] = states[idx].total_score;
}

void reinitialise_dead_instances(
    BoardState* d_states,
    SAState* d_sa_states,
    int* d_best_scores,
    int* h_best_scores,
    int blocks, int threads,
    unsigned long long seed)
{
    reinit_kernel << <blocks, threads >> > (
        d_states, d_sa_states, d_best_scores, d_idTable, d_horizontal_pairs, d_vertical_pairs, seed);
    cudaDeviceSynchronize();
}
struct CheckpointInfo {
    long chunk;
    std::string filename;
};


// Builds a checkpoint filename from a chunk number
std::string checkpointFilename(long chunk) {
    char buf[64];
    snprintf(buf, sizeof(buf), "checkpoint_%08ld.dat", chunk);
    return std::string(buf);
}

std::vector<CheckpointInfo> listCheckpoints() {
    std::vector<CheckpointInfo> results;
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA("checkpoint_*.dat", &findData);
    if (hFind == INVALID_HANDLE_VALUE) return results;

    do {
        std::string name = findData.cFileName;
        // filename format: checkpoint_00012300.dat -> extract the numeric part
        size_t start = strlen("checkpoint_");
        size_t end = name.find(".dat");
        if (end == std::string::npos || end <= start) continue;
        long chunkNum = atol(name.substr(start, end - start).c_str());
        results.push_back({ chunkNum, name });
    } while (FindNextFileA(hFind, &findData));
    FindClose(hFind);

    std::sort(results.begin(), results.end(),
        [](const CheckpointInfo& a, const CheckpointInfo& b) { return a.chunk > b.chunk; }); // newest first
    return results;
}



void launch_sa_gpu(BoardState* cpu_result) {
    // --- Allocations ---
    BoardState* d_states;
    BoardState* d_best_states;
    SAState* d_sa_states;
    int* d_best_scores;
    int* d_terminate;
    int edge_print_flag = 0;
    int board_print_flag = 0;

    cudaMalloc(&d_states, NUM_INSTANCES * sizeof(BoardState));
    cudaMalloc(&d_best_states, NUM_INSTANCES * sizeof(BoardState));
    cudaMalloc(&d_sa_states, NUM_INSTANCES * sizeof(SAState));
    cudaMalloc(&d_best_scores, NUM_INSTANCES * sizeof(int));
    cudaMalloc(&d_terminate, sizeof(int));

    // --- Host allocations ---
    int* h_best_scores = (int*)malloc(
        NUM_INSTANCES * sizeof(int));

    // --- Initialise boards on CPU ---
    for (int idx = 0; idx < NUM_INSTANCES; idx++) {
        h_best_scores[idx] = 5000;
    }

    // --- Copy to GPU ---
    cudaMemset(d_terminate, 0, sizeof(int));

    cudaMalloc(&d_idTable, TABLE_BITS * sizeof(uint16_t));
    cudaMemcpy(d_idTable, idTable, TABLE_BITS * sizeof(uint16_t), cudaMemcpyHostToDevice);
    // d_table/table no longer needed - can remove the cudaMalloc/cudaMemcpy for those

    cudaMalloc(&d_horizontal_pairs, 240 * NUM_INSTANCES * sizeof(uint8_t));
    cudaMalloc(&d_vertical_pairs, 240 * NUM_INSTANCES * sizeof(uint8_t));
    // --- Copy constants ---
    cudaMemcpyToSymbol(d_BigMap, BigMap, sizeof(d_BigMap));
    cudaMemcpyToSymbol(d_hpTemplate, h_hpTemplate, sizeof(h_hpTemplate));
    cudaMemcpyToSymbol(d_vpTemplate, h_vpTemplate, sizeof(h_vpTemplate));
    cudaMemcpyToSymbol(d_border_edge_index, h_border_edge_index, sizeof(h_border_edge_index));
    cudaMemcpyToSymbol(d_inner_edge_index, h_inner_edge_index, sizeof(h_inner_edge_index));
    cudaMemcpyToSymbol(d_edge_index, h_edge_index, sizeof(h_edge_index));

    // --- Launch config ---
    int threads_per_block = THREADS_PER_BLOCK;
    int blocks = (NUM_INSTANCES + threads_per_block - 1)
        / threads_per_block;

    unsigned long long seed = (unsigned long long)time(NULL);

    // --- Initialise SA states on GPU ---
    sa_init_kernel << <blocks, threads_per_block >> > (
        d_states, d_sa_states, d_best_scores, d_idTable, d_horizontal_pairs, d_vertical_pairs, seed);
    cudaDeviceSynchronize();

    printf("GPU initialised %d instances\n", NUM_INSTANCES);
    printf("Starting chunk-based SA...\n\n");
    int device;
    cudaGetDevice(&device);
    cudaDeviceProp prop;
    cudaGetDeviceProperties(&prop, device);
    printf("Max threads per block: %d\n", prop.maxThreadsPerBlock);
    printf("Max blocks per SM: %d\n", prop.maxBlocksPerMultiProcessor);
    printf("Number of SMs: %d\n", prop.multiProcessorCount);
    printf("Warp size: %d\n", prop.warpSize);
    printf("Max threads per SM: %d\n", prop.maxThreadsPerMultiProcessor);
    printf("Launching %d blocks of %d threads = %d total threads\n",
        blocks, threads_per_block, blocks * threads_per_block);

    int numBlocks;
    cudaOccupancyMaxActiveBlocksPerMultiprocessor(
        &numBlocks, sa_kernel_chunk, threads_per_block, 0);
    printf("Max active blocks per SM: %d\n", numBlocks);
    printf("Theoretical occupancy: %d%%\n",
        numBlocks * threads_per_block * 100 / prop.maxThreadsPerMultiProcessor);
    struct cudaFuncAttributes attr;
    cudaFuncGetAttributes(&attr, sa_kernel_chunk);
    printf("Registers per thread: %d\n", attr.numRegs);
    printf("Local memory per thread: %d bytes\n", (int)attr.localSizeBytes);
    printf("Shared memory per thread: %d bytes\n", (int)attr.sharedSizeBytes);
    printf("Max threads per block: %d\n", attr.maxThreadsPerBlock);

    // --- Chunk loop ---

#define CHECKPOINT_INTERVAL_CHUNKS 100//should be 100
#define CHECKPOINT_PATH "checkpoint.dat"

// --- at startup, before the main loop ---
    //long chunk = loadCheckpoint(CHECKPOINT_PATH, NUM_INSTANCES,
    //    d_states, d_best_states, d_best_scores, d_sa_states);
    //if (chunk < 0) {
    //    chunk = 0;


    int chunk = 0;
    int overall_best = 5000;
    int overall_best_instance = 0;
    int done = 0;
    int T = time(NULL);
    int et = 0;


    while (!done) {
        // Run one chunk
        sa_kernel_chunk << <blocks, threads_per_block >> > (
            d_states, d_best_states, d_best_scores,
            d_sa_states, d_terminate,
            //d_table,          // <-- new: global memory sources for shared-mem load
            d_idTable,
            d_horizontal_pairs,
            d_vertical_pairs,
            ITERATIONS_PER_CHUNK, chunk);
        // Wait for chunk to complete
        cudaDeviceSynchronize();

        cudaError_t err = cudaGetLastError();
        if (err != cudaSuccess) {
            printf("Kernel error: %s\n",
                cudaGetErrorString(err));
            _getch();
            break;
        }

        // Copy scores back
        cudaMemcpy(h_best_scores, d_best_scores,
            NUM_INSTANCES * sizeof(int),
            cudaMemcpyDeviceToHost);

        chunk++;


        if (_kbhit()) {
            int key = _getch();
            switch (key) {
            case 'e':
            case 'E': {
                edge_print_flag = 1;
                break;
            }
            case 'b':
            case 'B': {
                board_print_flag = 1;
                break;
            }
            case 's':
            case 'S': {
                std::string fname = checkpointFilename(chunk);
                saveCheckpoint(fname.c_str(), chunk, NUM_INSTANCES,
                    d_states, d_best_states, d_best_scores, d_sa_states,d_horizontal_pairs,d_vertical_pairs);
                printf("Manual checkpoint saved: %s\n", fname.c_str());
                break;
            }

            case 'l':
            case 'L': {
                auto checkpoints = listCheckpoints();
                if (checkpoints.empty()) {
                    printf("No checkpoints found.\n");
                    break;
                }
                printf("Available checkpoints:\n");
                for (size_t i = 0; i < checkpoints.size(); i++)
                    printf("  [%zu] chunk %ld  (%s)\n", i, checkpoints[i].chunk, checkpoints[i].filename.c_str());
                printf("Enter checkpoint number and press Enter (blank to cancel): ");

                long sel = readNumberFromConsole();
                if (sel < 0 || sel >= (long)checkpoints.size()) {
                    printf("Cancelled.\n");
                    break;
                }

                long loadedChunk = loadCheckpoint(checkpoints[sel].filename.c_str(), NUM_INSTANCES,
                    d_states, d_best_states, d_best_scores, d_sa_states,d_horizontal_pairs,d_vertical_pairs);
                if (loadedChunk >= 0) {
                    chunk = loadedChunk;
                    printf("Loaded checkpoint, resuming from chunk %ld.\n", chunk);
                }
                else {
                    printf("Load failed.\n");
                }
                break;
            }

            default:
                printf("Key '%c' pressed - no action bound.\n", key);
                break;
            }
        }

        // Analyse results
        int best = h_best_scores[0];
        int worst = h_best_scores[0];
        int winner = 0;
        long total = 0;
        int active_count = 0;
        int phase2_count = 0;

        for(int i = 0; i < NUM_INSTANCES; i++) {
            if (h_best_scores[i] < CHOP40_LIMIT) {
                if (!extractInstanceSlice(h_best_hp, d_horizontal_pairs, i, NUM_INSTANCES)) {
                    printf("Failed to extract horizontal_pairs for instance %d\n", i);
                }
                if (!extractInstanceSlice(h_best_vp, d_vertical_pairs, i, NUM_INSTANCES)) {
                    printf("Failed to extract vertical_pairs for instance %d\n", i);
                }
                save_chop40(i);
            }

		}

        for (int i = 0; i < NUM_INSTANCES; i++) {
            if (h_best_scores[i] < best) {
                best = h_best_scores[i];
                winner = i;
            }
            if (h_best_scores[i] > worst)
                worst = h_best_scores[i];
            total += h_best_scores[i];
            if (h_best_scores[i] <= 256) phase2_count++;
        }


        float average = (float)total / NUM_INSTANCES;

        if (best < overall_best) {
            overall_best = best;
            overall_best_instance = winner;
        }

        if (chunk % CHECKPOINT_INTERVAL_CHUNKS == 0) {
            std::string fname = checkpointFilename(chunk);
            saveCheckpoint(fname.c_str(), chunk, NUM_INSTANCES,
                d_states, d_best_states, d_best_scores, d_sa_states,d_horizontal_pairs,d_vertical_pairs);
			cudaMemcpy(cpu_result, &d_best_states[winner],  // Copy the best state to CPU but not overall_best_instance, just the current best
                sizeof(BoardState),
                cudaMemcpyDeviceToHost);

			//save_board_and_pieces(cpu_result, best, winner);//best should be the same as cpu_result->total_score
        }

        // Count active instances
        // (need to copy sa_states to check - do every 10 chunks)
        if (chunk % 1 == 0) {
            SAState* h_sa_states = (SAState*)malloc(
                NUM_INSTANCES * sizeof(SAState));
            cudaMemcpy(h_sa_states, d_sa_states,
                NUM_INSTANCES * sizeof(SAState),
                cudaMemcpyDeviceToHost);
            for (int i = 0; i < NUM_INSTANCES; i++){
                if (h_sa_states[i].active)active_count++;
                else{
                    cudaMemcpy(cpu_result, &d_best_states[i],
                        sizeof(BoardState),
                        cudaMemcpyDeviceToHost);
                    cpu_result->iterations_without_improvement = h_sa_states[i].iterations_without_improvement;
                    cpu_result->current_temperature = h_sa_states[i].temperature;
                    printf("inactive %d ", i);
                    print_state(cpu_result);
                }
            }
            free(h_sa_states);
        }

        if (chunk % 1 == 0) {
            SAState* h_sa_states = (SAState*)malloc(
                NUM_INSTANCES * sizeof(SAState));
            cudaMemcpy(h_sa_states, d_sa_states,
                NUM_INSTANCES * sizeof(SAState),
                cudaMemcpyDeviceToHost);
            et = time(NULL) - T;
            T = time(NULL);
            // Report on phase 2 threads
            printf("\n--- Generation %d SAState Diagnostics ---\n", chunk);
            printf("Thread  Score  Temp        IWI   Reheats  LastReheatGen  Active Elapsed time = %d\n", et);

            for (int i = 0; i < NUM_INSTANCES; i++) {
                if (h_best_scores[i] <= (h_best_scores[winner]+2)) {  
                //if (i < 4) {  // sample
                    printf("%6d  %5d  %8.5f  %5d  %7d  %13d  %6d %3d\n",
                        i,
                        h_best_scores[i],
                        h_sa_states[i].temperature,
                        h_sa_states[i].iterations_without_improvement,
                        h_sa_states[i].total_reheats,
                        h_sa_states[i].last_reheat_gen,
                        h_sa_states[i].active,
                        i % 24);
                }
            }

            // Summary statistics
            int never_reheated = 0;
            int frozen = 0;  // temperature near zero
            for (int i = 0; i < NUM_INSTANCES; i++) {
                if (h_sa_states[i].total_reheats == 0) never_reheated++;
                if (h_sa_states[i].temperature < 0.001f) frozen++;
            }
            printf("Never reheated: %d\n", never_reheated);
            printf("Frozen (temp<0.001): %d\n", frozen);
            printf("Active instances: %d\n", active_count);
            printf("-------------------------------------------\n\n");
            cudaMemcpy(cpu_result, &d_best_states[overall_best_instance],
                sizeof(BoardState),
                cudaMemcpyDeviceToHost);
            cpu_result->iterations_without_improvement = h_sa_states[overall_best_instance].iterations_without_improvement;
            cpu_result->current_temperature = h_sa_states[overall_best_instance].temperature;

            //}
            //display current best state
            cudaMemcpy(cpu_result, &d_best_states[winner],  // Copy the best state to CPU but not overall_best_instance, just the current best
                sizeof(BoardState),
                cudaMemcpyDeviceToHost);
            cpu_result->iterations_without_improvement = h_sa_states[overall_best_instance].iterations_without_improvement;
            cpu_result->current_temperature = h_sa_states[overall_best_instance].temperature;
            printf("%d ", winner);
            print_state(cpu_result);
            free(h_sa_states);

        }

        // Phase indicator
        const char* phase;
        if (overall_best > 256)       phase = "P1";
        else if (overall_best == 256) phase = "P1->P2";
        else                          phase = "P2";

        printf("[chunk %4d] Winner=%-4d Best=%-4d Worst=%-4d "
            "Avg=%6.1f Phase2=%-4d "
            "OverallBest=%-4d (inst %d) %s\n",
            chunk,winner, best, worst, average,
            phase2_count, overall_best,
            overall_best_instance, phase);

        if (edge_print_flag) {

            if (!extractInstanceSlice(h_best_hp, d_horizontal_pairs, winner, NUM_INSTANCES)) {
                printf("Failed to extract horizontal_pairs for instance %d\n", winner);
            }
            if (!extractInstanceSlice(h_best_vp, d_vertical_pairs, winner, NUM_INSTANCES)) {
                printf("Failed to extract vertical_pairs for instance %d\n", winner);
            }
            edge_print();

            edge_print_flag = 0;

            // Now h_best_hp[i] / h_best_vp[i] are plain contiguous arrays, i = 0..239,
            // exactly like the pre-SoA layout - safe to pass into your existing print_state-style logic.
        }

        if (board_print_flag) {

            if (!extractInstanceSlice(h_best_hp, d_horizontal_pairs, winner, NUM_INSTANCES)) {
                printf("Failed to extract horizontal_pairs for instance %d\n", winner);
            }
            if (!extractInstanceSlice(h_best_vp, d_vertical_pairs, winner, NUM_INSTANCES)) {
                printf("Failed to extract vertical_pairs for instance %d\n", winner);
            }
            save_board_and_pieces();

            board_print_flag = 0;

            printf("Back safely\n");

            // Now h_best_hp[i] / h_best_vp[i] are plain contiguous arrays, i = 0..239,
            // exactly like the pre-SoA layout - safe to pass into your existing print_state-style logic.
        }


        // Reinitialise dead instances every 10 chunks
        if (chunk % 1 == 0) {
            reinitialise_dead_instances(
                d_states, d_sa_states,
                d_best_scores, h_best_scores,
                blocks, threads_per_block, seed + chunk);
        }

        // Termination
        if (overall_best == 0) {
            printf("\nSolution found! instance %d\n",
                overall_best_instance);
            done = 1;
        }

        if (chunk > 10000) {
            printf("\nMax chunks reached\n");
            done = 1;
        }
    }

    // Signal kernel to stop
    int term = 1;
    cudaMemcpy(d_terminate, &term, sizeof(int),
        cudaMemcpyHostToDevice);

    // Copy winner
    cudaMemcpy(cpu_result, &d_best_states[overall_best_instance],
        sizeof(BoardState),
        cudaMemcpyDeviceToHost);

    printf("Final best score: %d (instance %d)\n",
        overall_best, overall_best_instance);

    // Cleanup
    cudaFree(d_states);
    cudaFree(d_best_states);
    cudaFree(d_sa_states);
    cudaFree(d_best_scores);
    cudaFree(d_terminate);
    //cudaFree(d_table);
    cudaFree(d_idTable);
    cudaFree(d_horizontal_pairs);
    cudaFree(d_vertical_pairs);
    //free(h_states);
    free(h_best_scores);
}

