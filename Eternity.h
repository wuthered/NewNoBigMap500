//__constant__ int d_infile[256][5];
//__constant__ uint8_t d_lut_infile_rot[256][4][4];
#define NUM_COLORS   23
#define TABLE_BITS   (NUM_COLORS * NUM_COLORS * NUM_COLORS * NUM_COLORS)  // 279841
#define TABLE_WORDS  ((TABLE_BITS + 31) / 32)                            // 8746

//__constant__ uint8_t d_isBorderH[240];
//__constant__ uint8_t d_isBorderV[240];
__constant__ int d_BigMap[480];  // uploaded once via cudaMemcpyToSymbol
__constant__ uint8_t d_hpTemplate[24][240];
__constant__ uint8_t d_vpTemplate[24][240];
__constant__ int d_border_edge_index[24];
__constant__ int d_inner_edge_index[24];
__constant__ int d_edge_index[24];

//__constant__ CornerEntry d_CornerHash[CORNER_HASH_SIZE];
//__shared__ unsigned int s_table[TABLE_WORDS];;

// index into the transposed flat array
inline __device__ __host__ int hpIndex(int i, int t) { return i * NUM_INSTANCES + t; }
inline __device__ __host__ int vpIndex(int i, int t) { return i * NUM_INSTANCES + t; }

// ---- index math (same as before, no __device__ for CPU testing) ----
static inline __device__ int pieceIndex(int c0, int c1, int c2, int c3) {
    return ((c0 * NUM_COLORS + c1) * NUM_COLORS + c2) * NUM_COLORS + c3;
}

static inline __device__ void setPieceExists(unsigned int* table, int c0, int c1, int c2, int c3) {
    int idx = pieceIndex(c0, c1, c2, c3);
    table[idx >> 5] |= (1u << (idx & 31));   // plain OR is fine single-threaded on CPU
}

static inline __device__ int pieceExists(const unsigned int* table, int c0, int c1, int c2, int c3) {
    int idx = pieceIndex(c0, c1, c2, c3);
    return (table[idx >> 5] >> (idx & 31)) & 1u;
}

inline __device__ int getPieceIdOrZero(const uint16_t* __restrict__ d_idTable, int c0, int c1, int c2, int c3) {
    int idx = pieceIndex(c0, c1, c2, c3);
    return d_idTable[idx];   // 0 = no match, 1-256 = piece ID + 1
}

// Pack 4 edges into one unsigned int (5 bits each, max edge value 22)
inline  __device__ unsigned int pack_edges(int* norm) {
    return ((unsigned int)norm[0] << 15) |
        ((unsigned int)norm[1] << 10) |
        ((unsigned int)norm[2] << 5) |
        (unsigned int)norm[3];
}

inline  __device__ void normalise(int a, int b, int c, int d, int* norm) {
    int edges[4] = { a, b, c, d };
    int min_idx = 0;

    for (int i = 1; i < 4; i++) {
        if (edges[i] < edges[min_idx]) {
            min_idx = i;
        }
        else if (edges[i] == edges[min_idx]) {
            // compare full rotation lexicographically
            int better = 0;
            for (int k = 1; k < 4; k++) {
                int ei = edges[(i + k) % 4];
                int em = edges[(min_idx + k) % 4];
                if (ei < em) { better = 1; break; }
                if (ei > em) { better = 0; break; }
            }
            if (better) min_idx = i;
        }
    }

    for (int i = 0; i < 4; i++)
        norm[i] = edges[(min_idx + i) % 4];
}

// FNV-1a hash of packed edges
inline  __device__ unsigned int hash_packed(unsigned int packed) {
    unsigned int h = 2166136261u;
    h ^= (packed & 0xFF);         h *= 16777619u;
    h ^= ((packed >> 8) & 0xFF);  h *= 16777619u;
    h ^= ((packed >> 16) & 0xFF); h *= 16777619u;
    h ^= ((packed >> 24) & 0xFF); h *= 16777619u;
    return h % HASH_SIZE;
}

inline  __device__ int check_and_insert(PieceHash* ph, int a, int b, int c, int d) {
    int norm[4];
    normalise(a, b, c, d, norm);
    unsigned int packed = pack_edges(norm);
    unsigned int h = hash_packed(packed);
    unsigned int start = h;

    while (ph->entries[h] != HASH_EMPTY) {
        if (ph->entries[h] == packed)
            return 1;  // genuine duplicate
        h = (h + 1) % HASH_SIZE;
        if (h == start) return 1;  // table full - shouldn't happen
    }
    ph->entries[h] = packed;
    return 0;
}



// Optimized single-edge lookup that avoids division and modulo overhead
inline __device__ int getPieceEdge_Fast(uint8_t* d_hp, uint8_t* d_vp, int t, const BoardState* state, int i, int edgeIdx) {
    int x = i & 15;  // Faster bitwise equivalent to i % 16
    int y = i >> 4;  // Faster bitwise equivalent to i / 16

    switch (edgeIdx) {
    case 0: return (y == 0) ? 0 : d_vp[vpIndex(x + (y - 1) * 16,t)];
    case 1: return (x == 15) ? 0 : d_hp[hpIndex(x + y * 15,t)];
    case 2: return (y == 15) ? 0 : d_vp[vpIndex(x + y * 16,t)];
    case 3: return (x == 0) ? 0 : d_hp[hpIndex(x - 1 + y * 15,t)];
    }
    return 0;
}

// Returns all 4 edges for the piece at board position (x, y), computed on demand
// from horizontal_pairs / vertical_pairs instead of a stored pieces[] array.
inline __device__ void getPieceEdges(uint8_t* d_hp, uint8_t* d_vp, int t, const BoardState* state, int x, int y, int* edges) {
    edges[0] = (y == 0) ? 0 : d_vp[vpIndex(x + (y - 1) * 16,t)];
    edges[1] = (x == 16 - 1) ? 0 : d_hp[hpIndex(x + y * (16 - 1),t)];
    edges[2] = (y == 16 - 1) ? 0 : d_vp[vpIndex(x + y * 16,t)];
    edges[3] = (x == 0) ? 0 : d_hp[hpIndex(x - 1 + y * (16 - 1),t)];
}

inline __device__ int getPieceEdge(uint8_t* d_hp, uint8_t* d_vp, int t, int x, int y, int edgeIdx) {
    switch (edgeIdx) {
    case 0: return (y == 0) ? 0 : d_vp[vpIndex(x + (y - 1) * 16, t)];
    case 1: return (x == 16 - 1) ? 0 : d_hp[hpIndex(x + y * 15, t)];
    case 2: return (y == 16 - 1) ? 0 : d_vp[vpIndex(x + y * 16, t)];
    case 3: return (x == 0) ? 0 : d_hp[hpIndex(x - 1 + y * 15, t)];
    }
    return 0;
}

inline __device__ int getPieceEdgeByIndex(uint8_t* d_hp, uint8_t* d_vp, int t, int i, int edgeIdx) {
    int x = i % 16, y = i / 16;
    return getPieceEdge(d_hp, d_vp, t, x, y, edgeIdx);
}

//// Single-edge variant, useful when you only need one edge and want to avoid
//// computing all 4 (e.g. if a caller only ever reads edges[l] for one l).
//inline __device__ int getPieceEdge(const BoardState* state, int x, int y, int edgeIdx) {
//    switch (edgeIdx) {
//    case 0: return (y == 0) ? 0 : d_vp[vpIndex(x + (y - 1) * 16,t)];
//    case 1: return (x == 16 - 1) ? 0 : d_hp[hpIndex(x + y * (16 - 1),t)];
//    case 2: return (y == 16 - 1) ? 0 : d_vp[vpIndex(x + y * 16,t)];
//    case 3: return (x == 0) ? 0 : d_hp[hpIndex(x - 1 + y * (16 - 1),t)];
//    }
//    return 0; // unreachable
//}
//// Same as getPieceEdge, but takes a flat piece index (0-255) directly,
//// matching how pieces[i].edges[e] was indexed before.
//inline __device__ int getPieceEdgeByIndex(const BoardState* state, int i, int edgeIdx) {
//    int x = i % 16;
//    int y = i / 16;
//    return getPieceEdge(state, x, y, edgeIdx);
//}


inline __device__ int matchE2_gpu(uint8_t* d_hp, uint8_t* d_vp, int t, BoardState* state, const uint16_t* __restrict__ d_idTable) {
    int count = 0;
    int invMap[23];
    uint32_t seenMask[8] = { 0 };  // 256 bits, tracks which infile piece IDs already counted

    for (int i = 0; i < 256; i++) {
        int b0 = getPieceEdgeByIndex(d_hp, d_vp, t, i, 0);
        int b1 = getPieceEdgeByIndex(d_hp, d_vp, t, i, 1);
        int b2 = getPieceEdgeByIndex(d_hp, d_vp, t, i, 2);
        int b3 = getPieceEdgeByIndex(d_hp, d_vp, t, i, 3);

        int pieceIdPlus1 = getPieceIdOrZero(d_idTable, b0, b1, b2, b3);
        if (pieceIdPlus1 != 0) {
            int pieceId = pieceIdPlus1 - 1;
            int word = pieceId >> 5;
            int bit = pieceId & 31;
            if (!((seenMask[word] >> bit) & 1u)) {
                seenMask[word] |= (1u << bit);
                count++;
            }
        }
    }
    return count;
}




inline __device__ int claudeMap_gpu(uint8_t* d_hp, uint8_t* d_vp, int t, BoardState* state, const uint16_t* __restrict__ d_idTable)
{

    return matchE2_gpu(d_hp, d_vp, t,state,d_idTable);
}


// Function to check if a piece has rotational symmetry
inline  __device__ bool has_rotational_symmetry(Piece piece) { //now checks for double pairs
    if (piece.edges[0] == piece.edges[1] && piece.edges[2] == piece.edges[3])return true;
    if (piece.edges[1] == piece.edges[2] && piece.edges[3] == piece.edges[0])return true;
    if (piece.edges[0] == piece.edges[2] && piece.edges[1] == piece.edges[3])return true;
    return false;
}




// Function to check if a piece has sides the same
inline  __device__ void same_sides(Piece* piece, SameSidesResult* out) {
    int a, b, c, d;
    a = piece->edges[0];
    b = piece->edges[1];
    c = piece->edges[2];
    d = piece->edges[3];
    out->result = 3;
    if (a == b && a == c) { out->Triple = a; out->Extra = d; return; }
    if (b == c && b == d) { out->Triple = b; out->Extra = a; return; }
    if (c == d && c == a) { out->Triple = c; out->Extra = b; return; }
    if (d == a && d == b) { out->Triple = d; out->Extra = c; return; }
    if (a == c) {
        if (b == d) { out->result = 0; return; }//don't allow double opposites
        out->Opposite = a;
        if (!b)out->Extra = d;
        if (!d)out->Extra = b;
        out->result = 1; return;
    }
    if (b == d) {
        out->Opposite = b;
        if (!a)out->Extra = c;
        if (!c)out->Extra = a;
        out->result = 1; return;
    }
    out->result = 2;
    if (a == b || a == d) { out->Adjacent = a; return; }
    if (b == c || c == d) { out->Adjacent = c; return; }
    out->result = 0; return;
}



// Encode "which array + which index" instead of a raw pointer,
// since GPU threads need per-thread undo state, not a shared static pointer.
struct SwapState {
    int idx1, isH1;   // isH1: 1 = horizontal_pairs, 0 = vertical_pairs
    int idx2, isH2;
};

inline __device__ uint8_t readEdge(uint8_t* d_hp, uint8_t* d_vp, int t, int idx, int isH) {
    return isH ? d_hp[hpIndex(idx, t)] : d_vp[vpIndex(idx, t)];
}
inline __device__ void writeEdge(uint8_t* d_hp, uint8_t* d_vp, int t, int idx, int isH, uint8_t val) {
    if (isH) d_hp[hpIndex(idx, t)] = val;
    else     d_vp[vpIndex(idx, t)] = val;
}

inline __device__ void swap_edges_gpu(uint8_t* d_hp, uint8_t* d_vp, int t,
    SwapState* sw, curandState* rng_state, int undo) {
    if (undo) {
        uint8_t temp = readEdge(d_hp, d_vp, t, sw->idx1, sw->isH1);
        writeEdge(d_hp, d_vp, t, sw->idx1, sw->isH1, readEdge(d_hp, d_vp, t, sw->idx2, sw->isH2));
        writeEdge(d_hp, d_vp, t, sw->idx2, sw->isH2, temp);
        return;
    }
	int cycle = t % 24;
    int A = d_edge_index[cycle], B = d_border_edge_index[cycle], C = B / 2, D = d_inner_edge_index[cycle], E = D - B, F = E / 2, G = A - D, H = G / 2;
    int rng = curand(rng_state) % A;
    if (rng < B) {
        sw->isH1 = (rng < C) ? 1 : 0;
        sw->idx1 = d_BigMap[rng];
        rng = curand(rng_state) % B;
        sw->isH2 = (rng < C) ? 1 : 0;
        sw->idx2 = d_BigMap[rng];
    }
    else if (rng < D) {
        rng -= B;
        sw->isH1 = (rng < F) ? 1 : 0;
        sw->idx1 = d_BigMap[rng + B];
        rng = curand(rng_state) % E;
        sw->isH2 = (rng < F) ? 1 : 0;
        sw->idx2 = d_BigMap[rng + B];
    }
    else {
        rng -= D;
        sw->isH1 = (rng < H) ? 1 : 0;
        sw->idx1 = d_BigMap[rng + D];
        rng = curand(rng_state) % G;
        sw->isH2 = (rng < H) ? 1 : 0;
        sw->idx2 = d_BigMap[rng + 108];
    }

    uint8_t temp = readEdge(d_hp, d_vp, t, sw->idx1, sw->isH1);
    writeEdge(d_hp, d_vp, t, sw->idx1, sw->isH1, readEdge(d_hp, d_vp, t, sw->idx2, sw->isH2));
    writeEdge(d_hp, d_vp, t, sw->idx2, sw->isH2, temp);
}

inline __device__ int evaluate_state_gpu(uint8_t* d_hp,uint8_t* d_vp,int t, BoardState* state, const uint16_t* __restrict__ d_idTable) {
    //PieceHash ph;
    //for (int i = 0; i < HASH_SIZE; i++) ph.entries[i] = HASH_EMPTY;

    int opposites[24] = { 0 };
    int adjacents24[6] = { 0 };
    int adjacents25[13] = { 0 };
    int inner_opposites24[6] = { 0 };
    int inner_opposites25[13] = { 0 };
    int border_opposites[6] = { 0 };
    int border_extras24[6] = { 0 };
    int border_extras25[13] = { 0 };
    int piece_count = 0;
    int rot_distribution[10] = { 0 };
    int pairs_count = 0;
    int opposites_count = 0;
    int border_opposites_count=0;
    int inner_opposites_count=0;
    
    state->Triple_count = 0;
    state->Extra_count = 0;
    state->duplicate_count = 0;
    state->symmetry_count = 0;
    state->border_count = 0;
    state->triple_count = 0;
    state->inner_border_count = 0;
    state->hint_count = 0; ;
    state->corners_count = 0;//4;
    //for (int i = 0; i < 7; i++) state->edge_count[i] = 0;
    for (int i = 0; i < EDGE_COUNT; i++) state->edge_count[i] = 0;
    state->edge_count[7] = 256;//preset
    state->corners_count = 0;//try_corners(d_hp, d_vp, t, state);
    state->hint_count = 0;//count_hint_edge_matches(d_hp, d_vp, t, state);
    state->border_count = 0;// check_border_not_6(d_hp, d_vp, t, state);
    Piece new_piece;

    // Build pieces from edges
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            new_piece.edges[0] = (y == 0) ? 0 :
                d_vp[vpIndex(x + (y - 1) * 16,t)];
            new_piece.edges[1] = (x == 15) ? 0 :
                d_hp[hpIndex(x + y * (15),t)];
            new_piece.edges[2] = (y == 15) ? 0 :
                d_vp[vpIndex(x + y * 16,t)];
            new_piece.edges[3] = (x == 0) ? 0 :
                d_hp[hpIndex(x - 1 + y * (15),t)];

            if (has_rotational_symmetry(new_piece))
                state->symmetry_count++;

            //if (x != 0 && x != 15 && y != 0 && y != 15) {
            //    int rot;
            //    int rot2425 = 0;
            //    if (new_piece.edges[0] < 11) rot2425 += 8;
            //    if (new_piece.edges[1] < 11) rot2425 += 4;
            //    if (new_piece.edges[2] < 11) rot2425 += 2;
            //    if (new_piece.edges[3] < 11) rot2425 += 1;
            //    switch (rot2425) {
            //    case 0: { rot = 5; break; }
            //    case 1: case 2: case 4: case 8: { rot = 4; break; }
            //    case 3: case 6: case 12: case 9: { rot = 3; break; }
            //    case 7: case 14: case 13: case 11: { rot = 1; break; }
            //    case 5: case 10: { rot = 2; break; }
            //    case 15: { rot = 0; break; }
            //    default: { rot = 0; break; }
            //    }
            //    rot_distribution[rot]++;
            //}

            SameSidesResult ss;
            same_sides(&new_piece, &ss);
            switch (ss.result) {
            case 3: {
                int ti = 0;
                if ((ss.Triple == 18) & (ss.Extra == 10))state->Triple_count++;
                if ((ss.Triple == 13) & (ss.Extra == 18))state->Triple_count++;
                if ((ss.Triple == 15) & (ss.Extra == 9))state->Triple_count++;

                break;
            }

                  // --- THIS REPLACES THE INTERNALS OF CASE 1 AND CASE 2 ---
            case 2: {
                pairs_count++;
                break;
            }
            case 1: {
                opposites_count++;
                break;
            }
                  // case 3 remains completely untouched...
            }
        }
    }


    // Scores
    state->opposites_count = opposites_count;
    state->pairs_count = pairs_count;
    state->border_opposites_count= border_opposites_count;
    state->inner_opposites_count = inner_opposites_count;
    //state->edge_count[16] = 0;
    //int E2_rot_distribution[6] = { 2, 15, 17, 25, 87, 50 };
    //for (int i = 0; i < 6; i++)
    //    state->edge_count[16] += abs(rot_distribution[i] - E2_rot_distribution[i]);

    //int zero = 0;
    //for (int i = 0; i < 12; i++) {
    //    if (adjacents25[i] == 0) { zero = i; break; }
    //}

    //state->edge_count[0] = check_adjacents24_distribution(adjacents24);
    //state->edge_count[9] = check_adjacents25_distribution(adjacents25);
    //if (state->edge_count[9] == 0) {
    //    state->edge_count[3] = ((zero + 11) == d_hp[hpIndex(42,t)]) ? 0 : 1;
    //}
    //state->edge_count[1] = check_border_opposites_distribution(state, border_opposites);
    //state->edge_count[2] = check_inner_opposites24_distribution(inner_opposites24);
    //state->edge_count[11] = check_inner_opposites25_distribution(inner_opposites25);
    //state->edge_count[4] = 0;
    //state->edge_count[14] = check_border_extras24_distribution(border_extras24);
    //state->edge_count[15] = check_border_extras25_distribution(border_extras25);
    //check_inner_border_distribtion(d_hp, d_vp, t, state);
    //state->edge_count[12] = state->Count24;
    //state->edge_count[13] = state->Count25;

    state->triple_count = abs(state->Triple_count - 3);
    state->opposites_count = abs(state->opposites_count - 34);
    //state->inner_opposites_count = abs(state->inner_opposites_count - 20);
    //state->border_opposites_count = abs(state->border_opposites_count - 14);
    state->pairs_count = abs(state->pairs_count - 45);
    //state->hint_count = abs(state->hint_count - 11);
    //state->edge_count[5] = 0;//testing
    //state->edge_count[6] = state->Hints2425;
    //state->edge_count[17] = 0;//testing for operation
    //state->edge_count[8] = abs(compare_hints_tables(d_hp, d_vp, t, state));
    //state->edge_count[10] = Hint0_pair_24(d_hp, d_vp, t, state);

    // Phase 2 - E2 matching
    if (state->MapFlag)
        state->edge_count[7] = abs(255 - claudeMap_gpu(d_hp, d_vp, t, state,d_idTable));

    state->total_score =
        state->duplicate_count * 2 +
        state->symmetry_count +
        state->border_count * BBC +
        state->triple_count +
        state->opposites_count +
        state->inner_opposites_count +
        state->border_opposites_count +
        state->pairs_count +
        state->hint_count +
        state->corners_count +
        state->inner_border_count;
    for (int ii = 0; ii < EDGE_COUNT; ii++)
        state->total_score += state->edge_count[ii];
    if (!state->MapFlag)
    //if(1)
        state->total_score -= state->triple_count;//don't count this

    return state->total_score;
}

inline __device__ void initialize_state_gpu(uint8_t* d_hp, uint8_t* d_vp, int t, BoardState* state) {
    memset(state, 0, sizeof(BoardState));

    int Cycle = t % 24;
    for (int i = 0; i < 240; i++) {
        d_hp[hpIndex(i, t)] = d_hpTemplate[Cycle][i];
        d_vp[vpIndex(i, t)] = d_vpTemplate[Cycle][i];
    }


//// Function to initialize board state with proper edge distribution
//inline  __device__ void initialize_state_gpu(uint8_t* d_hp, uint8_t* d_vp, int t, BoardState* state) {
//    // Zero the whole struct first, so every field has a defined value
//// before any specific initialization below - eliminates uninitialized-read bugs
//// for any field not explicitly set elsewhere in this function or evaluate_state_gpu.
//    memset(state, 0, sizeof(BoardState));
//
//    //still need to lock 28 edges in place. Do this first?
//
//        // Generate edges with proper distribution
//
//    int border_edges[480] = { 0 };// = generate_edge_list();
//    int* inner_edges = border_edges + 52;
//    int* edges = border_edges + 108;
//    int edge_index = 0;
//    int inner_edge_index = 0;
//    int border_edge_index = 0;
//    int Cycle = t % 24;
//    int EdgeTypeCounts[NUM_EDGE_TYPES] = {
//        12, 12, 12, 12, 12,           // First 5 types have 12 each
//        24, 24, 24, 24, 24,           // Next 5 types have 24 each
//        25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25  // Last 12 types have 25 each
//    };
//
//    const int inner_border[56] = { 6,6,6,6,7,7,7,7,7,8,8,8,9,9,9,10,11,12,12,13,13,13,14,14,14,14,15,15,15,15,15,15,16,16,16,16,17,17,18,18,18,19,19,19,19,19,19,20,20,20,20,21,21,21,22,22 };
//    const int Vpos[14] = { 18,34,29,45,119,135,194,210,205,221,0,15,239,224 }; //should be ignored
//    const int Hpos[14] = { 32,31,43,42,127,126,197,196,208,207,0,14,239,225 }; //should be ignored
//    const int Vedge[24][14] = { {22,12,22,22,8,9,20,21,16,15,3,1,3,3},
//{22,12,22,22,8,9,20,21,16,15,3,1,2,2},
//{22,12,22,22,8,9,20,21,16,15,3,2,4,3},
//{22,12,22,22,8,9,20,21,16,15,3,2,2,1},
//{22,12,22,22,8,9,20,21,16,15,3,3,4,2},
//{22,12,22,22,8,9,20,21,16,15,3,3,3,1},
//{22,12,22,22,8,9,20,21,16,15,4,1,3,3},
//{22,12,22,22,8,9,20,21,16,15,4,1,2,2},
//{22,12,22,22,8,9,20,21,16,15,4,2,3,3},
//{22,12,22,22,8,9,20,21,16,15,4,2,2,1},
//{22,12,22,22,8,9,20,21,16,15,4,3,3,2},
//{22,12,22,22,8,9,20,21,16,15,4,3,3,1},
//{22,12,22,22,8,9,20,21,16,15,3,1,4,3},
//{22,12,22,22,8,9,20,21,16,15,3,1,2,1},
//{22,12,22,22,8,9,20,21,16,15,3,1,3,3},
//{22,12,22,22,8,9,20,21,16,15,3,1,2,1},
//{22,12,22,22,8,9,20,21,16,15,3,3,3,1},
//{22,12,22,22,8,9,20,21,16,15,3,3,4,1},
//{22,12,22,22,8,9,20,21,16,15,2,1,4,2},
//{22,12,22,22,8,9,20,21,16,15,2,1,3,1},
//{22,12,22,22,8,9,20,21,16,15,2,1,3,2},
//{22,12,22,22,8,9,20,21,16,15,2,1,3,1},
//{22,12,22,22,8,9,20,21,16,15,2,2,3,1},
//{22,12,22,22,8,9,20,21,16,15,2,2,4,1},
//    };
//
//
//    const int Hedge[24][14] = { {11,13,18,20,9,12,9,12,21,17,1,4,2,2},
//{11,13,18,20,9,12,9,12,21,17,1,4,3,3},
//{11,13,18,20,9,12,9,12,21,17,1,3,1,2},
//{11,13,18,20,9,12,9,12,21,17,1,3,3,4},
//{11,13,18,20,9,12,9,12,21,17,1,2,1,3},
//{11,13,18,20,9,12,9,12,21,17,1,2,2,4},
//{11,13,18,20,9,12,9,12,21,17,1,3,2,2},
//{11,13,18,20,9,12,9,12,21,17,1,3,3,3},
//{11,13,18,20,9,12,9,12,21,17,1,3,1,2},
//{11,13,18,20,9,12,9,12,21,17,1,3,3,3},
//{11,13,18,20,9,12,9,12,21,17,1,2,1,3},
//{11,13,18,20,9,12,9,12,21,17,1,2,2,3},
//{11,13,18,20,9,12,9,12,21,17,2,3,1,2},
//{11,13,18,20,9,12,9,12,21,17,2,3,3,4},
//{11,13,18,20,9,12,9,12,21,17,2,4,1,2},
//{11,13,18,20,9,12,9,12,21,17,2,4,3,3},
//{11,13,18,20,9,12,9,12,21,17,2,2,1,4},
//{11,13,18,20,9,12,9,12,21,17,2,2,1,3},
//{11,13,18,20,9,12,9,12,21,17,3,3,1,3},
//{11,13,18,20,9,12,9,12,21,17,3,3,2,4},
//{11,13,18,20,9,12,9,12,21,17,3,4,1,3},
//{11,13,18,20,9,12,9,12,21,17,3,4,2,3},
//{11,13,18,20,9,12,9,12,21,17,3,3,1,4},
//{11,13,18,20,9,12,9,12,21,17,3,3,1,3} };
//
//
//    for (int i = 0; i < 240; i++) {
//        d_hp[hpIndex(i, t)] = 0;
//        d_vp[vpIndex(i, t)] = 0;
//    }
//
//    for (int i = 0; i < 14; i++) {   //preload h and v pairs with hints and corners
//        d_hp[hpIndex(Hpos[i], t)] = Hedge[Cycle][i];
//        d_vp[hpIndex(Vpos[i], t)] = Vedge[Cycle][i];
//    }
//
//    for (int i = 0; i < 14; i++) {  //these are no longer available
//        EdgeTypeCounts[Hedge[Cycle][i] - 1]--;   //is it right to -1?
//        EdgeTypeCounts[Vedge[Cycle][i] - 1]--;
//    }
//
//    int index = 0;
//    // Fill array according to distribution
//    for (int type = 0; type < 5; type++) {
//        for (int count = 0; count < EdgeTypeCounts[type]; count++) {
//            border_edges[index++] = type + 1;  // Using 1-based indexing for edge types
//        }
//    }
//
//    for (int i = 0; i < 56; i++) {
//        inner_edges[i] = inner_border[i]; //need to exclude these from interior next
//        EdgeTypeCounts[inner_border[i] - 1]--;
//        index++;
//    }
//
//    index = 0;
//    for (int type = 5; type < NUM_EDGE_TYPES; type++) {
//        for (int count = 0; count < EdgeTypeCounts[type]; count++) {
//            edges[index++] = type + 1;  // Using 1-based indexing for edge types
//        }
//    }
//
//    // Create horizontal pairs
//    for (int i = 0; i < 16 * (16 - 1); i++) {
//        if (d_hp[hpIndex(i, t)])continue;
//        if (i < 15 || i>224) {//need a border edge < 6
//            d_hp[hpIndex(i, t)] = border_edges[border_edge_index];
//            border_edge_index++;
//        }
//        else if (i % 15 == 0 || (i + 1) % 15 == 0) {
//            d_hp[hpIndex(i, t)] = inner_edges[inner_edge_index];
//            inner_edge_index++;
//        }
//        else {
//            d_hp[hpIndex(i, t)] = edges[edge_index];
//            edge_index++;
//        }
//    }
//
//    // Create vertical pairs
//    for (int i = 0; i < 16 * (16 - 1); i++) {
//        if (d_vp[vpIndex(i, t)])continue;
//        if (i % 16 == 0 || (i + 1) % 16 == 0) {//need a border edge < 6
//            d_vp[vpIndex(i, t)] = border_edges[border_edge_index];
//            border_edge_index++;
//        }
//        else if (i < 16 || i>223) {
//            d_vp[vpIndex(i, t)] = inner_edges[inner_edge_index];
//            inner_edge_index++;
//        }
//        else {
//            d_vp[vpIndex(i, t)] = edges[edge_index];
//            edge_index++;
//        }
//    }
//}

    // Initialize border edges (using 0 for grey edges)
    //for (int i = 0; i < BORDER_EDGES; i++) {
    //    state->border_edges[i] = 0;
    //}

        if (t == 0) {
        //for (int i = 0; i < 240; i++) {
        //    printf("%3d %3d %3d\n", i, d_hp[hpIndex(i, t)], d_vp[vpIndex(i, t)]);
        //}
        int top_edge, right_edge, left_edge, bottom_edge;
        for (int y = 0; y < 16; y++) {
            // Print top edges row
            for (int x = 0; x < 16; x++) {
                top_edge = (y == 0) ? 0 :
                    d_vp[vpIndex(x + (y - 1) * 16, t)];
                printf("  %2d", top_edge);
            }

            printf("\n");

            // Print middle row with left/right edges
            for (int x = 0; x < 16; x++) {
                left_edge = (x == 0) ? 0 :
                    d_hp[vpIndex(x - 1 + y * (16 - 1), t)];
                right_edge = (x == 16 - 1) ? 0 :
                    d_hp[vpIndex(x + y * (16 - 1), t)];
                printf("%2d  ", left_edge);
            }

            printf("%2d\n", right_edge);
        }
        // Print bottom edges row
        for (int x = 0; x < 16; x++) {
            int y = 15;
            bottom_edge = (y == 16 - 1) ? 0 :
                d_vp[vpIndex(x + y * 16, t)];
            printf("  %2d", bottom_edge);
        }
        printf("\n");
    }
    return;
}





