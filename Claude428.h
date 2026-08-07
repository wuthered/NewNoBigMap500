#pragma once
#include <stdio.h> // Add this at the top of the file to define FILE
#include <cuda_runtime.h>
#include <curand_kernel.h>
#include <time.h>
#include "device_launch_parameters.h"
#define BOARD_SIZE 16
#define NUM_PIECES 256
#define INTERNAL_EDGES 480
#define BORDER_EDGES 64
#define INITIAL_TEMP 2.0f //very sensitive to this value,
#define COOLING_RATE 0.9995
#define MIN_TEMP 0.00000
#define ITERATIONS_PER_TEMP 100
#define NUM_EDGE_TYPES 23
#define EDGE_COUNT 20
#define BBC 1
//#define CORNER_HASH_SIZE 4096
#define HASH_SIZE 512
#define NUM_INSTANCES  15360
#define THREADS_PER_BLOCK 128
//#define HASH_SIZE 64
#define HASH_EMPTY 0xFFFFFFFF
#define REHEAT_COUNT 50
#define ITERATIONS_PER_CHUNK 100000//reduced to test nsight
#define CHOP40_LIMIT 11

typedef struct {
    float temperature;
    int iterations_without_improvement;
    int reheating_count;
    int best_energy;
    int active;
    curandState rng;
    // Diagnostics
    int total_reheats;        // cumulative reheats ever
    int last_reheat_gen;      // which generation last reheated
    float last_reheat_temp;   // temperature when last reheated
    int phase2_gen;           // which generation entered phase 2
} SAState;

typedef struct {
    unsigned int entries[HASH_SIZE];  // packed edges, HASH_EMPTY if unused
} PieceHash;


typedef struct {
    int first;
    int second;
} Pair;

//typedef struct {
//    int idx1;
//    int idx2;
//    int rng;
//} SwapState;


typedef struct {
    unsigned int key;    // 0xFFFFFFFF = empty
    int value;
} CornerEntry;



typedef struct {
    int edges[4];  // top, right, bottom, left
} Piece;



typedef struct {
    int edge1;
    int edge2;
} EdgePair;

typedef struct {
    int duplicate_count;
    int symmetry_count;
    int border_count;
    int triple_count;
    int opposites_count;
    int pairs_count;
    int inner_border_count;
    int border_opposites_count;
    int inner_opposites_count;
    int hint_count;
    int corners_count;
    int edge_count[EDGE_COUNT];//allow for individual tweaking
    int total_score;
    int Triples[20];
    int Extras[20];
    int Triple_count;
    int Extra_count;
    int MapFlag;
    int SaveFlag;
    int Order;
    int success;
    int Printing;
    float current_temperature;
	int iterations_without_improvement;
    
} BoardState;

typedef struct {
    int Triple;
    int Adjacent;
    int Opposite;
    int Extra;
    int result;  // the 0,1,2,3 return value
    int Dummy;
} SameSidesResult;


void show_hints(FILE* fout, BoardState* state);
void save_board_and_pieces(void);
void print_board(BoardState* state);
void print_pieces(BoardState* state);
void rotate_and_print_pieces(BoardState* state);
void print_state(BoardState* state);
int claudeMap(int t, BoardState* state);
//__device__ void mapE2(BoardState* state);
//int claudeMap_gpu(int t, BoardState* state);
//__device__ int compare_hints_tables(uint8_t* d_hp, uint8_t* d_vp, int t, BoardState* state);
//int corners(int a, int b, int c, int d, int e, int f, int g, int h);
//void generate_corner_lookup(BoardState *state);
//int check_border_opposites_distribution(BoardState *state,int opposites[]);
//void generate_hints_table(BoardState *state);
//void generate_triple_hints_table(BoardState *state);
__device__ int try_corners(uint8_t* d_hp, uint8_t* d_vp, int t, BoardState* state);
void edge_print(void);
void save_record(BoardState *state,int t);
//__device__ unsigned int pack_corner_key(int a,int b,int c,int d,int e,int f,int g,int h);
//__device__ int evaluate_state_gpu(BoardState* state);
//__device__ void initialize_state_gpu(BoardState* state);
void initialize_state(BoardState* state);
void launch_sa_gpu(BoardState* cpu_result);
__global__ void sa_kernel(
    BoardState* states,
    BoardState* best_states,
    int* best_scores,
    unsigned long long seed);
#pragma warning(disable : 4996)
//inline __device__ void swap_edges_gpu(BoardState* state, SwapState* sw, curandState* rng_state, int undo);
long loadCheckpoint(const char* path,
    int expectedNumInstances,
    BoardState* d_states,
    BoardState* d_best_states,
    int* d_best_scores,
    SAState* d_sa_states,
    uint8_t* d_horizontal_pairs,
    uint8_t* d_vertical_pairs);
    

bool saveCheckpoint(const char* path,
    long chunk,
    int numInstances,
    BoardState* d_states,
    BoardState* d_best_states,
    int* d_best_scores,
    SAState* d_sa_states,
    uint8_t* d_horizontal_pairs,
    uint8_t* d_vertical_pairs);
bool extractInstanceSlice(uint8_t* h_out, const uint8_t* d_soa_array, int t, int numInstances);
void save_chop40(int instance);

long readNumberFromConsole();
inline int getPieceEdgeByIndex_cpu(const BoardState* state, int i, int edgeIdx);
inline __device__ int matchE2_gpu(uint8_t*,uint8_t*,int t, BoardState* state, const uint8_t* __restrict__ d_idTable);

uint8_t h_best_hp[];
uint8_t h_best_vp[];

//extern uint8_t* d_idTable;
//extern uint8_t* idTable;
//extern unsigned int* table;
//extern unsigned int* d_table;