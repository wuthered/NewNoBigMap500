
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "claude428.h"
#include <math.h>
#include <conio.h>
#include "cuda_runtime.h"
#include "device_launch_parameters.h"

extern CornerEntry CornerHash[CORNER_HASH_SIZE];
//typedef struct {
//    int first;
//    int second;
//} Pair;


extern int infile[256][5];

// Function to count occurrences of each character
void countOccurrences(Pair pairs[], int size, int count[6]) {
    for (int i = 0; i < size; i++) {
        count[pairs[i].first]++;
        count[pairs[i].second]++;
    }
}

// Function to find the unique character that appears exactly once
char findUniqueChar(Pair pairs[], int size) {
    int count[6] = { 0 };
    int onlyone = 0;
    int one = 0;
    countOccurrences(pairs, size, count);

    for (int i = 0; i < 6; i++) {
        if (count[i] == 1) {
            onlyone++;
            one = i;
        }
    }
    if (onlyone == 1)return one;
    return '\0'; // No unique character found
}

// Function to map the constant pairs to the given pairs
int mapPairs(BoardState *state,Pair constant[], Pair given[], int size) {
    // Create arrays to store the mappings of each character
    int map[6] = { 0 };  // To store mapping from constant to given pattern
    int reverseMap[6] = { 0 }; // To store reverse mapping for cross-checking
    int check[4] = { 0 };//which givens have been checked
    char next;
    state->success = 0;
    for (int i = 0; i < 4; i++)check[i] = 0;
    int a, b, c, d;//unique,previoous,plus,extra,not used
    int order;


    // Step 1: Identify the unique character in the constant and given pattern
    char uniqueConstant = findUniqueChar(constant, size);
    char uniqueGiven = findUniqueChar(given, size);

    if (uniqueConstant == '\0' || uniqueGiven == '\0') {
        return 0;
    }

    // Step 2: Establish the first mapping between the unique characters
    map[uniqueConstant] = uniqueGiven;
    reverseMap[uniqueGiven] = uniqueConstant;

    // Step 3: Map the remaining characters based on the given pairs
    int i = 0;
    int c1 = constant[i].first;
    int c2 = constant[i].second;

    //			if (map[c1] && map[c2]) continue;  // Skip if both are already mapped

    for (int j = 0; j < 4; j++) { //look for the matching B
        int g1 = given[j].first;
        int g2 = given[j].second;

        if (g1 == uniqueGiven)return 0;//can't use reversed

        if (g2 != uniqueGiven)continue;
        a = g2;//for order
        b = g1;//for order
        map[c1] = g1;
        reverseMap[g1] = c1;
        map[c2] = g2;
        reverseMap[g2] = c2;
        state->success++;
        next = g1;
        check[j] = 1;
        break;
    }



    //			printf("Mapping: %d -> %d and %d -> %d\n", c1, map[c1], c2, map[c2]);
    for (int j = 0; j < 4; j++) { //look for the matching next
        int g1 = given[j].first;
        int g2 = given[j].second;
        if (g1 != next)continue;
        if (reverseMap[g2])continue; //already mapped
        for (int k = 0; k < 4; k++) {
            c1 = constant[k].first;
            c2 = constant[k].second;
            if (c1 != 1)continue;
            if (map[c2])continue;
            map[c2] = g2;
            c = g2;//for order
            reverseMap[g2] = c2;
            state->success++;
            break;
        }
        next = g2;
        check[j] = 1;
        break;
    }

    for (int j = 0; j < 4; j++) { //look for the matching next
        int g1 = given[j].first;
        int g2 = given[j].second;
        if (g1 != next)continue;
        if (reverseMap[g2])continue; //already mapped
        for (int k = 0; k < 4; k++) {
            c1 = constant[k].first;
            c2 = constant[k].second;
            if (c1 != 3)continue;
            if (map[c2])continue;
            map[c2] = g2;
            d = g2;//for order
            reverseMap[g2] = c2;
            state->success++;
            break;
        }
        next = g2;
        check[j] = 1;
        break;
    }

    for (int j = 0; j < 4; j++) { //still one left to check
        if (!check[j]) {
            int g1 = given[j].first;
            int g2 = given[j].second;
            if (map[2] == g1 && map[3] == g2)state->success++;
            break;
        }
    }
    order = 0;
    if (state->success == 4) {
        int n = 15 - (a + b + c + d);//not used
        order = (n << 12) + (a << 9) + (b << 6) + (c << 3) + d;
        // Add a counter to generate_corner_lookup
    }
    return order;

}

unsigned int pack_corner_key(int a, int b, int c, int d,
    int e, int f, int g, int h) {
    return (a << 21) | (b << 18) | (c << 15) | (d << 12) |
        (e << 9) | (f << 6) | (g << 3) | h;
}



void generate_corner_lookup(BoardState* state) {
    // clear hash
    memset(CornerHash, 0xFF, sizeof(CornerHash));

    Pair constant[] = {{1,4},{2,3},{3,2},{1,3}};
    for (int a=0;a<5;a++)
    for (int b=0;b<5;b++)
    for (int c=0;c<5;c++)
    for (int d=0;d<5;d++)
    for (int e=0;e<5;e++)
    for (int f=0;f<5;f++)
    for (int g=0;g<5;g++)
    for (int h=0;h<5;h++) {
        Pair given[] = {{a+1,b+1},{c+1,d+1},
                        {e+1,f+1},{g+1,h+1}};
        int order = mapPairs(state, constant, given, 4);
        if (state->success == 4) {
            unsigned int key = (a << 21) | (b << 18) | (c << 15) | (d << 12) |
                (e << 9) | (f << 6) | (g << 3) | h;
            unsigned int slot = (key * 2654435761u) % CORNER_HASH_SIZE;
            // linear probe
            while (CornerHash[slot].key != 0xFFFFFFFF)
                slot = (slot+1) % CORNER_HASH_SIZE;
            CornerHash[slot].key   = key;
            CornerHash[slot].value = order;
        }
    }
}

void generate_hints_table(BoardState *state) {
    int hints18[18] = { 0,1,2,3,4,5,8,9,11,12,13,15,16,17,18,20,21,22 };
    int hints_table_distribution[7] = { 0 };//this is how many of each type occur
    for (int i = 0; i < 256; i++) {
        state->hints_table[i] = 0;
        for (int j = 1; j < 5; j++) {
            for (int k = 0; k < 18; k++) {
                if (hints18[k] == infile[i][j])state->hints_table[i]++;
            }
        }
        printf("%3d %d\n", i, 4 - state->hints_table[i]);
    }

    for (int i = 60; i < 256; i++) {//walk through the table for inner
        hints_table_distribution[state->hints_table[i]]++;//count each type
    }

    for (int i = 0; i < 60; i++) {//walk through the table for border
        hints_table_distribution[state->hints_table[i] + 2]++;//count each type
    }

    for (int i = 0; i < 7; i++) {
        printf("%d %d\n", i, hints_table_distribution[i]);
    }
}

int repeat257(BoardState* state) {
    int rval = 0;
    //int hints_table_distribution[5] = { 0 };//this is how many of each type occur
    //int hints25[25] = { 0 };
    //int used[23] = { 0 };
    //int count = 0;
    //for (int i = 0; i < 5; i++) {
    //    for (int j = 0; j < 4; j++) {
    //        int k = state->hints[i][j];
    //        if (!used[k])hints25[count++] = k;
    //        used[k]++;
    //    }
    //    //        if(count>12)break;
    //}
    //for (int i = 5; i > -1; i--)hints25[count++] = i;
    ////    if(count!=12)return 1000; //tables don't match yet

    //for (int i = 0; i < 256; i++) {
    //    state->hints_table[i] = 0;
    //    for (int j = 0; j < 4; j++) {
    //        for (int k = 0; k < count; k++) {
    //            if (hints25[k] == getPieceEdgeByIndex_cpu(state,i,j))state->hints_table[i]++;
    //        }
    //    }
    //    //        printf("%3d %d\n",i,4-state->hints_table[i]);
    //}
    //for (int i = 0; i < 256; i++) {//walk through the table
    //    hints_table_distribution[state->hints_table[i]]++;//count each type
    //    if (state->hints_table[i] == 0)state->Hint0 = i;

    //}
    //int k = 0;
    //for (int i = 0; i < 5; i++)k += hints_table_distribution[i];

    //if (k != 256) {
    //    printf("%d ", k);
    //    _getch();
    //    repeat257(state);
    //}

    //int rval = abs(hints_table_distribution[0] - 1) +
    //    abs(hints_table_distribution[1] - 7) +
    //    abs(hints_table_distribution[2] - 56) +
    //    abs(hints_table_distribution[3] - 107) +
    //    abs(hints_table_distribution[4] - 85);

    return rval;
}


//generate hints_table then go through it looking for 3 matches. Copy to hints3
//while rotating to leave 4th edge at right
void generate_triple_hints_table(BoardState *state) {
    int hints18[18] = { 0,1,2,3,4,5,8,9,11,12,13,15,16,17,18,20,21,22 };
    int hints_table_distribution[5] = { 0 };//this is how many of each type occur
    int new_table[256][4];//copy infile without index
    int hints3[256][4];
    int count = 0;
    for (int i = 0; i < 256; i++) {
        state->hints_table[i] = 0;
        for (int j = 1; j < 5; j++) {
            new_table[i][j - 1] = infile[i][j];
            for (int k = 0; k < 18; k++) {
                if (hints18[k] == infile[i][j])state->hints_table[i]++;
            }
        }
        printf("%3d %d\n", i, state->hints_table[i]);
    }
    for (int i = 0; i < 256; i++) {//walk through the table
        if (state->hints_table[i] == 1) {
            int j, k = 0;
            for (j = 0; j < 4; j++) {
                int hint = 0;
                for (k = 0; k < 18; k++) {
                    if (hints18[k] == new_table[i][j]) { hint = 1; break; }
                }
                if (!hint)break; //find first non hint
            }
            for (; j < 8; j++) {
                int hint = 0;
                for (k = 0; k < 18; k++) {
                    if (hints18[k] == new_table[i][j % 4]) { hint = 1; break; }
                }
                if (hint)break;//then next hint
            }
            int m = 0;
            for (int l = j; l < j + 4; l++) {//l starts at first hint edge
                hints3[count][m++] = new_table[i][l % 4];
            }
            count++;
        }
    }
    for (int i = 0; i < count; i++) {
        printf("%d %d %d %d\n", hints3[i][0], hints3[i][1], hints3[i][2], hints3[i][3]);
    }
    //    getch();
}


