

#include <stdio.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include "Claude428.h"
#include <conio.h>
#include "Eternity.h"

int BigMap[480];
uint16_t idTable[TABLE_BITS];
//uint8_t horizontal_pairs[240][NUM_INSTANCES];  // note the transpose
//uint8_t vertical_pairs[240][NUM_INSTANCES];
// host side, once:
uint8_t h_hpTemplate[24][240], h_vpTemplate[24][240];
int h_border_edge_index[24], h_inner_edge_index[24], h_edge_index[24];

BoardState mystate;
BoardState copystate;

int infile[256][5] = {
                {0,0,0,1,3},
    {1,0,0,1,4},{2,0,0,2,3},{3,0,0,3,2},{4,0,1,6,1},{5,0,1,7,2},{6,0,1,9,1},{7,0,1,9,5},{8,0,1,12,3},{9,0,1,14,4},{10,0,1,15,2},{11,0,1,19,4},
    {12,0,1,19,5},{13,0,1,21,4},{14,0,2,7,1},{15,0,2,8,3},{16,0,2,10,5},{17,0,2,13,5},{18,0,2,14,2},{19,0,2,15,2},{20,0,2,16,4},{21,0,2,17,1},
    {22,0,2,17,5},{23,0,2,18,1},{24,0,2,21,1},{25,0,3,6,2},{26,0,3,6,3},{27,0,3,7,3},{28,0,3,8,3},{29,0,3,14,5},{30,0,3,15,2},{31,0,3,18,3},
    {32,0,3,19,2},{33,0,3,19,4},{34,0,3,20,5},{35,0,3,22,4},{36,0,4,8,1},{37,0,4,11,5},{38,0,4,12,5},{39,0,4,13,2},{40,0,4,13,3},{41,0,4,15,1},
    {42,0,4,15,2},{43,0,4,15,3},{44,0,4,16,1},{45,0,4,18,4},{46,0,4,19,4},{47,0,4,20,4},{48,0,5,6,5},{49,0,5,7,1},{50,0,5,7,2},{51,0,5,9,1},
    {52,0,5,14,4},{53,0,5,16,4},{54,0,5,16,5},{55,0,5,19,3},{56,0,5,20,1},{57,0,5,20,5},{58,0,5,21,2},{59,0,5,22,3},{60,6,6,9,8},{61,6,6,10,14},
    {62,6,7,7,11},{63,6,8,6,19},{64,6,8,8,22},{65,6,8,10,10},{66,6,8,12,7},{67,6,8,18,9},{68,6,8,22,19},{69,6,11,11,14},{70,6,11,14,17},
    {71,6,12,10,8},{72,6,12,15,16},{73,6,12,18,15},{74,6,12,19,11},{75,6,13,10,15},{76,6,13,13,15},{77,6,14,11,20},{78,6,14,18,11},{79,6,14,20,21},
    {80,6,15,13,8},{81,6,16,8,8},{82,6,16,12,16},{83,6,17,8,13},{84,6,17,9,10},{85,6,17,19,17},{86,6,17,20,18},{87,6,18,6,21},{88,6,18,9,22},
    {89,6,18,16,20},{90,6,19,12,17},{91,6,19,13,15},{92,6,19,13,16},{93,6,19,16,21},{94,6,19,17,10},{95,6,21,21,11},{96,6,22,16,13},{97,6,22,18,19},
    {98,6,22,21,9},{99,6,22,22,21},{100,7,7,17,15},{101,7,7,17,20},{102,7,7,20,13},{103,7,7,22,9},{104,7,8,16,15},{105,7,9,11,19},{106,7,9,13,19},
    {107,7,9,16,15},{108,7,9,20,12},{109,7,10,15,17},{110,7,10,17,15},{111,7,11,18,13},{112,7,11,18,20},{113,7,12,10,16},{114,7,12,14,17},
    {115,7,12,17,12},{116,7,12,22,20},{117,7,13,11,21},{118,7,14,20,17},{119,7,15,19,22},{120,7,16,10,22},{121,7,18,9,20},{122,7,18,10,13},
    {123,7,18,18,15},{124,7,19,17,22},{125,7,19,21,15},{126,7,20,10,9},{127,7,20,13,21},{128,7,20,16,11},{129,7,20,18,19},{130,7,21,9,18},
    {131,7,21,17,10},{132,7,22,10,20},{133,7,22,12,16},{134,7,22,16,11},{135,7,22,20,18},{136,8,8,18,14},{137,8,9,9,11},{138,8,9,9,12},
    {139,8,9,9,17},{140,8,9,13,21},{141,8,9,15,9},{142,8,9,20,17},{143,8,9,21,21},{144,8,10,11,16},{145,8,11,8,17},{146,8,11,8,22},
    {147,8,11,11,10},{148,8,11,15,17},{149,8,13,9,12},{150,8,13,16,22},{151,8,14,12,12},{152,8,14,12,13},{153,8,14,22,20},{154,8,16,14,14},
    {155,8,16,14,17},{156,8,16,22,14},{157,8,18,14,20},{158,8,18,19,9},{159,8,19,21,21},{160,8,20,9,18},{161,8,20,10,18},{162,8,22,15,12},
    {163,8,22,16,20},{164,9,10,11,16},{165,9,10,16,19},{166,9,12,11,11},{167,9,13,12,15},{168,9,13,13,21},{169,9,14,16,19},{170,9,14,18,20},
    {171,9,14,21,12},{172,9,15,15,15},{173,9,15,17,18},{174,9,16,14,21},{175,9,17,14,13},{176,9,18,10,16},{177,9,19,17,20},{178,9,19,19,15},
    {179,9,20,14,20},{180,9,21,12,20},{181,9,21,14,12},{182,10,10,13,19},{183,10,11,22,14},{184,10,12,13,17},{185,10,12,19,19},{186,10,13,21,14},
    {187,10,14,10,21},{188,10,14,11,13},{189,10,14,20,13},{190,10,15,11,11},{191,10,15,15,18},{192,10,16,12,14},{193,10,17,21,12},{194,10,17,21,22},
    {195,10,17,22,15},{196,10,18,12,22},{197,10,18,13,19},{198,10,18,18,18},{199,10,19,13,11},{200,10,20,21,19},{201,10,20,22,14},{202,10,21,17,13},
    {203,10,21,17,19},{204,10,21,20,11},{205,10,21,22,21},{206,11,11,22,14},{207,11,12,13,22},{208,11,12,19,15},{209,11,14,12,13},{210,11,14,20,15},
    {211,11,15,11,20},{212,11,16,19,19},{213,11,17,11,18},{214,11,17,16,22},{215,11,17,22,21},{216,11,18,13,15},{217,11,20,16,17},{218,11,21,12,16},
    {219,11,22,12,20},{220,11,22,21,21},{221,11,22,21,22},{222,12,12,17,22},{223,12,12,18,14},{224,12,12,20,15},{225,12,14,13,15},{226,12,14,17,17},
    {227,12,16,13,19},{228,12,18,14,22},{229,12,18,20,19},{230,12,19,17,18},{231,12,19,17,21},{232,13,13,13,18},{233,13,14,20,16},{234,13,16,14,16},
    {235,13,16,14,18},{236,13,16,17,15},{237,13,17,16,20},{238,13,18,15,22},{239,13,18,21,15},{240,13,19,14,21},{241,13,19,16,21},{242,14,15,15,17},
    {243,14,15,18,19},{244,14,16,22,18},{245,14,21,20,22},{246,15,15,21,22},{247,15,16,17,16},{248,15,17,16,21},{249,15,18,20,21},{250,16,16,22,19},
    {251,16,17,19,17},{252,17,19,20,18},{253,18,20,21,20},{254,18,22,20,22},{255,19,22,21,22}
};


// Edge type distribution878
const int EDGE_TYPE_COUNTS[NUM_EDGE_TYPES] = {0,
        12, 12, 12, 12, 12,           // First 5 types have 12 each
        24, 24, 24, 24, 24,           // Next 5 types have 24 each
        25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25  // Last 12 types have 25 each
};


static void rotateEdges(const int in[4], int r, int out[4]) {
    for (int i = 0; i < 4; i++) {
        out[i] = in[(i - r + 4) % 4];
    }
}

void place_piece(int* etc, uint8_t* h_hp, uint8_t* h_vp, int x, int y, int p,int r) {
    int a, b, c, d,t;
	a = infile[p][1+(4-r)%4];
	b = infile[p][1 + (5- r) % 4];
	c = infile[p][1 + (6- r) % 4];
	d = infile[p][1 + (7- r) % 4];
     t = x + (y - 1) * 16;
    if (y > 0) {
        if (h_vp[t] == 0) { h_vp[t] = a; etc[a]--; }
        else if (h_vp[t] != a){ printf("Error: h_vp[%d] = %d, expected %d\n", t, h_vp[t], a); _getch();
        }
    }
     t = x + y * 15;
    if (x<15) {
        if (h_hp[t] == 0) { h_hp[t] = b; etc[b]--; }
        else if (h_hp[t] != b) {printf("Error: h_hp[%d] = %d, expected %d\n", t, h_hp[t], b); _getch();
        }
    }
     t = x + y * 16;
    if (y<15) {
        if (h_vp[t] == 0) { h_vp[t] = c; etc[c]--; }
        else if (h_vp[t] != c) {printf("Error: h_vp[%d] = %d, expected %d\n", t, h_vp[t], c); _getch();
        }
    }
     t = (x - 1) + y * 15;
    if (x>0) {
        if (h_hp[t] == 0) { h_hp[t] = d; etc[d]--; }
        else if (h_hp[t] != d) {printf("Error: h_hp[%d] = %d, expected %d\n", t, h_hp[t], d); _getch();
        }
    }
 //   if (x < 15)h_hp[x + y * 15] = b;
	//if (y < 15) h_vp[x + y * 16] = c;
	//if (x > 0) h_hp[(x - 1) + y * 15] = d;
 //   etc[a]--;
 //   etc[b]--;
 //   etc[c]--;
 //   etc[d]--;
}

void build_init_templates(uint8_t h_hpTemplate[24][240], uint8_t h_vpTemplate[24][240]) {
    for (int Cycle = 0; Cycle < 24; Cycle++) {
        uint8_t hp[240] = { 0 };
        uint8_t vp[240] = { 0 };

        int border_edges[480] = { 0 };
        //int* inner_edges = border_edges + 52;
        //int* edges = border_edges + 108;
        int edge_index = 0, inner_edge_index = 0, border_edge_index = 0;

        int EdgeTypeCounts[NUM_EDGE_TYPES] = {0,
            12, 12, 12, 12, 12,
            24, 24, 24, 24, 24,
            25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25
        };

        int InnerEdgeCounts[NUM_EDGE_TYPES] = { 0,0,0,0,0,0,4,5,3,3,1,1,2,3,4,6,4,2,3,6,4,3,2 };

        // Hpos, Vpos, Hedge, Vedge, inner_border - same const data as device version
        const int inner_border[56] = { 6,6,6,6,7,7,7,7,7,8,8,8,9,9,9,10,11,12,12,13,13,13,14,14,14,14,15,15,15,15,15,15,16,16,16,16,17,17,18,18,18,19,19,19,19,19,19,20,20,20,20,21,21,21,22,22 };
        const int Vpos[14] = { 0,15,239,224 }; //should be ignored
        const int Hpos[14] = { 0,14,239,225 }; //should be ignored
        const int Vedge[24][4] = { 
            {3,1,3,3},{3,1,2,2},{3,2,4,3},{3,2,2,1},{3,3,4,2},{3,3,3,1},{4,1,3,3},{4,1,2,2},
            {4,2,3,3},{4,2,2,1},{4,3,3,2},{4,3,3,1},{3,1,4,3},{3,1,2,1},{3,1,3,3},{3,1,2,1},
            {3,3,3,1},{3,3,4,1},{2,1,4,2},{2,1,3,1},{2,1,3,2},{2,1,3,1},{2,2,3,1},{2,2,4,1},
        };


        const int Hedge[24][4] = { 
            {1,4,2,2},{1,4,3,3},{1,3,1,2},{1,3,3,4},{1,2,1,3},{1,2,2,4},{1,3,2,2},{1,3,3,3},
            {1,3,1,2},{1,3,3,3},{1,2,1,3},{1,2,2,3},{2,3,1,2},{2,3,3,4},{2,4,1,2},{2,4,3,3},
            {2,2,1,4},{2,2,1,3},{3,3,1,3},{3,3,2,4},{3,4,1,3},{3,4,2,3},{3,3,1,4},{3,3,1,3} 
        };

        for (int i = 0; i < 4; i++) {
            hp[Hpos[i]] = Hedge[Cycle][i];
            vp[Vpos[i]] = Vedge[Cycle][i];
        }
        for (int i = 0; i < 4; i++) {
            EdgeTypeCounts[Hedge[Cycle][i] ]--;
            EdgeTypeCounts[Vedge[Cycle][i] ]--;
        }

        place_piece(EdgeTypeCounts, hp, vp, 2, 2, 207, 1);
        place_piece(EdgeTypeCounts, hp, vp, 13, 2, 254, 1);
        place_piece(EdgeTypeCounts, hp, vp, 2, 13, 180, 1);
        place_piece(EdgeTypeCounts, hp, vp, 13, 13, 248, 2);
        place_piece(EdgeTypeCounts, hp, vp, 7, 8, 138, 0);
        //place_piece(EdgeTypeCounts, hp, vp, 1, 0, 5, 0);//test error checking

        int index = 0;
        for (int type = 1; type < 6; type++)
            for (int count = 0; count < EdgeTypeCounts[type]; count++)
                border_edges[index++] = type;
        inner_edge_index = index;

        for (int type = 6; type < NUM_EDGE_TYPES; type++) {
            for (int count = 0; count < InnerEdgeCounts[type]; count++) {
                border_edges[index++] = type;
                EdgeTypeCounts[type]--;
            }
        }
		edge_index = index;

        for (int type= 6; type < NUM_EDGE_TYPES; type++)
            for (int count = 0; count < EdgeTypeCounts[type]; count++)
				border_edges[index++] = type;

        //for (int i = 0; i < 56; i++) {
        //    inner_edges[i] = inner_border[i];
        //    EdgeTypeCounts[inner_border[i] - 1]--;
        //    index++;
        //}

        //index = 0;
        //for (int type = 5; type < NUM_EDGE_TYPES; type++)
        //    for (int count = 0; count < EdgeTypeCounts[type]; count++)
        //        edges[index++] = type + 1;

        for (int i = 0; i < 240; i++) {
            if (hp[i]) continue;
            if (i < 15 || i > 224) {
                hp[i] = (uint8_t)border_edges[border_edge_index]; BigMap[border_edge_index++] = i;
            }
            else if (i % 15 == 0 || (i + 1) % 15 == 0) {
                hp[i] = (uint8_t)border_edges[inner_edge_index]; BigMap[inner_edge_index++] = i;
            }
            else {
                hp[i] = (uint8_t)border_edges[edge_index]; BigMap[edge_index++] = i;
            }
        }
        for (int i = 0; i < 240; i++) {
            if (vp[i]) continue;
            if (i % 16 == 0 || (i + 1) % 16 == 0) {
                vp[i] = (uint8_t)border_edges[border_edge_index]; BigMap[border_edge_index++] = i;
            }
            else if (i < 16 || i > 223) {
                vp[i] = (uint8_t)border_edges[inner_edge_index]; BigMap[inner_edge_index++] = i;
            }
            else {
                vp[i] = (uint8_t)border_edges[edge_index];  BigMap[edge_index++] = i;
            }
        }

        memcpy(h_hpTemplate[Cycle], hp, 240);
        memcpy(h_vpTemplate[Cycle], vp, 240);
		h_border_edge_index[Cycle] = border_edge_index;
		h_inner_edge_index[Cycle] = inner_edge_index;
		h_edge_index[Cycle] = edge_index;
    }
}


//void build_init_templates(uint8_t h_hpTemplate[24][240], uint8_t h_vpTemplate[24][240]) {
//    for (int Cycle = 0; Cycle < 24; Cycle++) {
//        uint8_t hp[240] = { 0 };
//        uint8_t vp[240] = { 0 };
//
//        int border_edges[480] = { 0 };
//        int* inner_edges = border_edges + 52;
//        int* edges = border_edges + 108;
//        int edge_index = 0, inner_edge_index = 0, border_edge_index = 0;
//
//        int EdgeTypeCounts[NUM_EDGE_TYPES] = {
//            12, 12, 12, 12, 12,
//            24, 24, 24, 24, 24,
//            25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25
//        };
//
//        // Hpos, Vpos, Hedge, Vedge, inner_border - same const data as device version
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
//        for (int i = 0; i < 14; i++) {
//            hp[Hpos[i]] = Hedge[Cycle][i];
//            vp[Vpos[i]] = Vedge[Cycle][i];
//        }
//        for (int i = 0; i < 14; i++) {
//            EdgeTypeCounts[Hedge[Cycle][i] - 1]--;
//            EdgeTypeCounts[Vedge[Cycle][i] - 1]--;
//        }
//
//        int index = 0;
//        for (int type = 0; type < 5; type++)
//            for (int count = 0; count < EdgeTypeCounts[type]; count++)
//                border_edges[index++] = type + 1;
//
//        for (int i = 0; i < 56; i++) {
//            inner_edges[i] = inner_border[i];
//            EdgeTypeCounts[inner_border[i] - 1]--;
//            index++;
//        }
//
//        index = 0;
//        for (int type = 5; type < NUM_EDGE_TYPES; type++)
//            for (int count = 0; count < EdgeTypeCounts[type]; count++)
//                edges[index++] = type + 1;
//
//        for (int i = 0; i < 16 * 15; i++) {
//            if (hp[i]) continue;
//            if (i < 15 || i > 224) { hp[i] = (uint8_t)border_edges[border_edge_index]; BigMap[border_edge_index++] = i;
//            }
//            else if (i % 15 == 0 || (i + 1) % 15 == 0) { hp[i] = (uint8_t)inner_edges[inner_edge_index]; BigMap[52 + inner_edge_index++] = i;
//            }
//            else { hp[i] = (uint8_t)edges[edge_index]; BigMap[108 + edge_index++] = i;
//            }
//        }
//        for (int i = 0; i < 16 * 15; i++) {
//            if (vp[i]) continue;
//            if (i % 16 == 0 || (i + 1) % 16 == 0) { vp[i] = (uint8_t)border_edges[border_edge_index]; BigMap[border_edge_index++] = i;
//            }
//            else if (i < 16 || i > 223) { vp[i] = (uint8_t)inner_edges[inner_edge_index]; BigMap[52 + inner_edge_index++] = i;
//            }
//            else { vp[i] = (uint8_t)edges[edge_index];  BigMap[108 + edge_index++] = i;
//            }
//        }
//
//        memcpy(h_hpTemplate[Cycle], hp, 240);
//        memcpy(h_vpTemplate[Cycle], vp, 240);
//    }
//}

//// Function to initialize board state with proper edge distribution
//void buildBigMap(void) {
//
//    //still need to lock 28 edges in place. Do this first?
//
//        // Generate edges with proper distribution
//    int border_edges[480] = { 0 };// = generate_edge_list();
//    int* inner_edges = border_edges + 52;
//    int* edges = border_edges + 108;
//    int edge_index = 0;
//    int inner_edge_index = 0;
//    int border_edge_index = 0;
//    int Cycle = 0;
//    int hp[240];
//    int vp[240];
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
//        hp[i] = 0;
//        vp[i] = 0;
//    }
//
//    for (int i = 0; i < 14; i++) {   //preload h and v pairs with hints and corners
//        hp[Hpos[i]] = Hedge[Cycle][i];
//        vp[Vpos[i]] = Vedge[Cycle][i];
//    }
//
//    for (int i = 0; i < 14; i++) {  //these are no longer available
//        EdgeTypeCounts[Hedge[Cycle][i] - 1]--;   //is it right to -1?
//        EdgeTypeCounts[Vedge[Cycle][i] - 1]--;
//    }
//
//    int index = 0;
//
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
//        if (hp[i])continue;
//        if (i < 15 || i>224) {//need a border edge < 6
//            hp[i] = border_edges[border_edge_index];
//            BigMap[border_edge_index++] = i;
//        }
//        else if (i % 15 == 0 || (i + 1) % 15 == 0) {
//            hp[i] = inner_edges[inner_edge_index];
//            BigMap[52 + inner_edge_index++] = i;
//        }
//        else {
//            hp[i] = edges[edge_index];
//            BigMap[108 + edge_index++] = i;
//        }
//    }
//
//    // Create vertical pairs
//    for (int i = 0; i < 16 * (16 - 1); i++) {
//        if (vp[i])continue;
//        if (i % 16 == 0 || (i + 1) % 16 == 0) {//need a border edge < 6
//            vp[i] = border_edges[border_edge_index];
//            BigMap[border_edge_index++] = i;
//        }
//        else if (i < 16 || i>223) {
//            vp[i] = inner_edges[inner_edge_index];
//            BigMap[52 + inner_edge_index++] = i;
//        }
//        else {
//            vp[i] = edges[edge_index];
//            BigMap[108 + edge_index++] = i;
//        }
//    }
//
//    //// Initialize border edges (using 0 for grey edges)
//    //for (int i = 0; i < BORDER_EDGES; i++) {
//    //    state->border_edges[i] = 0;
//    //}
//}


// idTable[idx] = 0 means "no infile piece has this edge combination in this rotation"
// idTable[idx] = p+1 means "infile piece p matches this edge combination in this rotation"
void buildTables(int infile[256][5], uint16_t idTable[TABLE_BITS]) {
    memset(idTable, 0, TABLE_BITS * sizeof(uint16_t));
    for (int p = 0; p < 256; p++) {
        int edges[4] = { infile[p][1], infile[p][2], infile[p][3], infile[p][4] };
        for (int r = 0; r < 4; r++) {
            int rotated[4];
            rotateEdges(edges, r, rotated);
            int idx = pieceIndex(rotated[0], rotated[1], rotated[2], rotated[3]);
            idTable[idx] = (uint16_t)(p + 1);
        }
    }
}


int main() {
    int k = 0;
    buildTables(infile, idTable);

    BoardState* state = &mystate;
    BoardState* beststate = &copystate;
    build_init_templates(h_hpTemplate, h_vpTemplate);
    //buildBigMap();
    state->Printing = 1;
//    test_evaluate_gpu_vs_cpu();
    int Walk = 1;
    while (1) {
        Walk++;
        state->MapFlag = 0;
        printf("MapFlag=0 \n");
        int t =(int) time(NULL);
		int ElapsedTime = 0;

        srand(t);
        if (state->Printing) {
            printf("Starting simulated annealing with Eternity II edge distribution... %d \n", t);
            printf("Edge type distribution:\n");
            printf("\n");
            for (int i = 0; i < NUM_EDGE_TYPES; i++) {
                printf("%2d ", i + 1);
            }
            printf("\n");
            for (int i = 0; i < NUM_EDGE_TYPES; i++) {
                printf("%2d ", EDGE_TYPE_COUNTS[i]);
            }
            printf("\n");
            printf("Starting simulated annealing...\n");
        }

        // In main() replace your CPU SA call with:
        BoardState result;
        launch_sa_gpu(&result);
        // result now contains the best board found across all GPU instances
//        simulated_annealing(state, beststate);
        beststate = &result;
        save_record(beststate, t);

        int edge_count = 0;
        for (int i = 0; i < EDGE_COUNT; i++)edge_count += beststate->edge_count[i];
        if (beststate->duplicate_count == 0 && beststate->symmetry_count == 0
            && beststate->border_count == 0
            && beststate->triple_count == 0
            && beststate->opposites_count == 0
            && beststate->pairs_count == 0
            && beststate->hint_count == 0
            && beststate->corners_count == 0
            && beststate->inner_border_count == 0
            && (edge_count - beststate->edge_count[7] - beststate->edge_count[8]) == 0) {

            if (state->Printing) {
                ////                evaluate_beststate(&solution);
                //print_board(beststate);
                //printf("\nHint0 is at %d\n", state->Hint0);
                ////for (int i = 0; i < 4; i++)printf("%d ", getPieceEdgeByIndex_cpu(state, 0, i));// ->pieces[state->Hint0].edges[i]);
                //printf("\nHint edges are ");
                //for (int i = 0; i < 5; i++) {
                //    for (int j = 0; j < 4; j++) {
                //        printf("%d ", state->hints[i][j]);
                //    }
                //}
                //printf("\n");
                //fprintf(stdout, "Triples are ");
                //for (int i = 0; i < abs(beststate->triple_count - 3); i++) {
                //    fprintf(stdout, "%d %d,  ", state->Triples[i], state->Extras[i]);
                //}
                //fprintf(stdout, "\n");
            }
            //				print_pieces(solution);
            rotate_and_print_pieces(beststate);
            //save_board_and_pieces(beststate, t, Walk);
            state->SaveFlag = 1;
            claudeMap(t, beststate);
            state->SaveFlag = 0;

        }
        else {
            if (state->Printing) {
                printf("\nBest solution found has %d duplicates , %d symmetric pieces, %d border pieces, %d triple pieces, %d opposites pieces,%d inner opposites,%d border , %d pairs pieces, %d inner pieces, %d hints, %d corners\n",
                    beststate->duplicate_count, beststate->symmetry_count, beststate->border_count, beststate->triple_count,
                    beststate->opposites_count,
                    beststate->inner_opposites_count,
                    beststate->border_opposites_count,
                    beststate->pairs_count, beststate->inner_border_count,
                    beststate->hint_count, beststate->corners_count);
            }
            if (state->Printing) {
                //                evaluate_beststate(&solution);
                //print_board(beststate);
                //printf("\nHint0 is at %d\n", state->Hint0);
                ////for (int i = 0; i < 4; i++)printf("%d ", getPieceEdgeByIndex_cpu(state, 0, i));// ->pieces[state->Hint0].edges[i]);
                //printf("\nHint edges are ");
                //for (int i = 0; i < 5; i++) {
                //    for (int j = 0; j < 4; j++) {
                //        printf("%d ", state->hints[i][j]);
                //    }
                //}
                //printf("\n");
                //fprintf(stdout, "Triples are ");
                //for (int i = 0; i < abs(beststate->triple_count - 3); i++) {
                //    fprintf(stdout, "%d %d,  ", state->Triples[i], state->Extras[i]);
                //}
                //fprintf(stdout, "\n");
            }

        }
        printf("%d %d ", beststate->border_count, k);

        // Cleanup
        printf("\nWalk=%d\n", Walk);
    }
    _getch();
    return 0;
}

