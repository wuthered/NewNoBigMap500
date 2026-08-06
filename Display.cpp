#include <stdio.h>
#include <tchar.h>
#include <stdbool.h>
#include "Claude428.h"
#include <math.h>

uint8_t h_best_hp[240];
uint8_t h_best_vp[240];

extern int infile[256][5];

// Function to print all pieces
void print_pieces(BoardState* state) {
//    printf("\nGenerated Pieces:\n\n");
//    //		Piece pieces[NUM_PIECES];
//    int piece_count = 0;
//
//    for (int y = 0; y < 16; y++) {
//        for (int x = 0; x < 16; x++) {
//            Piece piece;
//            piece.edges[0] = (y == 0) ? 0 :
//                d_vp[x + (y - 1) * 16];
//            piece.edges[1] = (x == 16 - 1) ? 0 :
//                d_hp[x + y * (16 - 1)];
//            piece.edges[2] = (y == 16 - 1) ? 0 :
//                d_vp[x + y * 16];
//            piece.edges[3] = (x == 0) ? 0 :
//                d_hp[x - 1 + y * (16 - 1)];
//
//            //modified to print the edges as an array
//            if (piece_count % 8 == 0)printf("\n");
//            printf("{%2d,%2d,%2d,%2d,%2d},",
//                piece_count,
//                piece.edges[0],
//                piece.edges[1],
//                piece.edges[2],
//                piece.edges[3]);
//            piece_count++;
//
////            pieces[piece_count++] = piece;
//        }
//    }
}

// Function to rotate and print all pieces
void rotate_and_print_pieces(BoardState* state) {
//    printf("\nRotated Pieces:\n\n");
//    //		Piece pieces[NUM_PIECES];
//    int piece_count = 0;
//    int i, j, k, l;
//    int sorting[256][6];
//    for (int y = 0; y < 16; y++) {
//        for (int x = 0; x < 16; x++) {
//            Piece piece;
//            int a, b, c, d;
//            int sort=1;
//            if (piece_count == 240) {
//                a = 0;
//            }
//            a = piece.edges[0] = (y == 0) ? 0 :
//                d_vp[x + (y - 1) * 16];
//            b = piece.edges[1] = (x == 16 - 1) ? 0 :
//                d_hp[x + y * (16 - 1)];
//            c = piece.edges[2] = (y == 16 - 1) ? 0 :
//                d_vp[x + y * 16];
//            d = piece.edges[3] = (x == 0) ? 0 :
//                d_hp[x - 1 + y * (16 - 1)];
//
//            long int abcd = a * 1000000 + b * 10000 + c * 100 + d;
//            long int bcda = b * 1000000 + c * 10000 + d * 100 + a;
//            long int cdab = c * 1000000 + d * 10000 + a * 100 + b;
//            long int dabc = d * 1000000 + a * 10000 + b * 100 + c;
//
//            if (abcd < bcda && abcd < cdab && abcd < dabc)sort = 1;
//            if (bcda < abcd && bcda < cdab && bcda < dabc)sort = 2;
//            if (cdab < bcda && cdab < abcd && cdab < dabc)sort = 3;
//            if (dabc < bcda && dabc < cdab && dabc < abcd)sort = 4;
//            switch (sort) {
//            case 1:i = a; j = b; k = c; l = d; break;
//            case 2:i = b; j = c; k = d; l = a; break;
//            case 3:i = c; j = d; k = a; l = b; break;
//            case 4:i = d; j = a; k = b; l = c; break;
//            }
//
//            sorting[piece_count][0] = i;
//            sorting[piece_count][1] = j;
//            sorting[piece_count][2] = k;
//            sorting[piece_count][3] = l;
//            sorting[piece_count][4] = i * 1000000 + j * 10000 + k * 100 + l;
//            sorting[piece_count][5] = piece_count;
//
//
//
//            if (piece_count % 8 == 0)printf("\n");
//            printf("{%2d,%2d,%2d,%2d,%2d},", piece_count, i, j, k, l);
//            piece_count++;
////            pieces[piece_count++] = piece;
//        }
//    }
//    // now sort the array
//    for (int ii = 0; ii < 256; ii++) {
//        int min = ii;
//        for (int jj = ii + 1; jj < 256; jj++) {
//            if (sorting[jj][4] < sorting[min][4])min = jj;
//        }
//        for (int kk = 0; kk < 6; kk++) {
//            int temp = sorting[min][kk];
//            sorting[min][kk] = sorting[ii][kk];
//            sorting[ii][kk] = temp;
//        }
//    }
//    for (int ii = 0; ii < 256; ii++) {
//        if (ii % 1 == 0)printf("\n");
//        printf("{%d,%d,%d,%d,%d,%d},", ii, sorting[ii][0], sorting[ii][1], sorting[ii][2], sorting[ii][3], sorting[ii][5]);
//    }
}


void edge_print(void) {
    //for (int i = 0; i < 240; i++) {
    //    printf("%3d %3d %3d\n", i, h_best_hp[i], h_best_vp[i]);
    //}
    int top_edge, right_edge, left_edge, bottom_edge;
    for (int y = 0; y < 16; y++) {
        // Print top edges row
        for (int x = 0; x < 16; x++) {
            top_edge = (y == 0) ? 0 :
                h_best_vp[x + (y - 1) * 16];
            printf("  %2d", top_edge);
        }

        printf("\n");

        // Print middle row with left/right edges
        for (int x = 0; x < 16; x++) {
            left_edge = (x == 0) ? 0 :
                h_best_hp[x - 1 + y * (16 - 1)];
            right_edge = (x == 16 - 1) ? 0 :
                h_best_hp[x + y * (16 - 1)];
            printf("%2d  ", left_edge);
        }

        printf("%2d\n", right_edge);
    }
    // Print bottom edges row
    for (int x = 0; x < 16; x++) {
        int y = 15;
        bottom_edge = (y == 16 - 1) ? 0 :
            h_best_vp[x + y * 16];
        printf("  %2d", bottom_edge);
    }
    printf("\n");
}



//
////
//// Function to print the board with colors/formatting
void print_board(BoardState* state) {
//
//    fprintf(stdout, "duplicates,symmetry,border<6,inner border distribution,pairs count,triple count,opposites count,inner and border opposites count");
//
//    edge_print(stdout, state);
}

void show_hints(FILE* fout, BoardState* state) {
    //fprintf(fout, "  %2d                 %2d \n", state->pieces[0].edges[0], state->pieces[15].edges[0]);
    //fprintf(fout, "%2d  %2d             %2d  %2d \n", state->pieces[0].edges[3], state->pieces[0].edges[1], state->pieces[15].edges[3], state->pieces[15].edges[1]);
    //fprintf(fout, "  %2d                 %2d \n", state->pieces[0].edges[2], state->pieces[15].edges[2]);
    //fprintf(fout, "      %2d         %2d \n", state->pieces[34].edges[0], state->pieces[45].edges[0]);
    //fprintf(fout, "    %2d  %2d     %2d  %2d \n", state->pieces[34].edges[3], state->pieces[34].edges[1], state->pieces[45].edges[3], state->pieces[45].edges[1]);
    //fprintf(fout, "      %2d         %2d \n", state->pieces[34].edges[2], state->pieces[45].edges[2]);
    //fprintf(fout, "           %2d \n", state->pieces[135].edges[0]);
    //fprintf(fout, "         %2d  %2d \n", state->pieces[135].edges[3], state->pieces[135].edges[1]);
    //fprintf(fout, "           %2d \n", state->pieces[135].edges[2]);
    //fprintf(fout, "      %2d         %2d \n", state->pieces[210].edges[0], state->pieces[221].edges[0]);
    //fprintf(fout, "    %2d  %2d     %2d  %2d \n", state->pieces[210].edges[3], state->pieces[210].edges[1], state->pieces[221].edges[3], state->pieces[221].edges[1]);
    //fprintf(fout, "      %2d         %2d \n", state->pieces[210].edges[2], state->pieces[221].edges[2]);
    //fprintf(fout, "  %2d                 %2d \n", state->pieces[240].edges[0], state->pieces[255].edges[0]);
    //fprintf(fout, "%2d  %2d             %2d  %2d \n", state->pieces[240].edges[3], state->pieces[240].edges[1], state->pieces[255].edges[3], state->pieces[255].edges[1]);
    //fprintf(fout, "  %2d                 %2d \n", state->pieces[240].edges[2], state->pieces[255].edges[2]);

    //fprintf(fout, "\nHint0 is at %d\n", state->Hint0);
    //for (int i = 0; i < 4; i++)fprintf(fout, "%d ", state->pieces[state->Hint0].edges[i]);
    //fprintf(fout, "\nHint edges are ");
    //for (int i = 0; i < 5; i++) {
    //    for (int j = 0; j < 4; j++) {
    //        fprintf(fout, "%d ", state->hints[i][j]);
    //    }
    //}
    //fprintf(fout, "\n");
    //fprintf(fout, "Triples are ");
    //for (int i = 0; i < abs(state->triple_count - 3); i++) {
    //    fprintf(fout, "%d %d ,  ", state->Triples[i], state->Extras[i]);
    //}
    //fprintf(fout, "\n");
}

void save_chop40(int instance) {
    char filename[64];
    sprintf_s(filename, "savechop40-%d.bin", instance%24);
    FILE* fout = NULL;
    fopen_s(&fout, filename, "ab");
    if (fout == NULL) {
        printf("no save chop40 file\n");
        return;
    }
    int edges[4] = { 0 };
    int i = 0;

    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            Piece piece;
            piece.edges[0] = (y == 0) ? 0 :
                h_best_vp[x + (y - 1) * 16];
            piece.edges[1] = (x == 16 - 1) ? 0 :
                h_best_hp[x + y * (16 - 1)];
            piece.edges[2] = (y == 16 - 1) ? 0 :
                h_best_vp[x + y * 16];
            piece.edges[3] = (x == 0) ? 0 :
                h_best_hp[x - 1 + y * (16 - 1)];

            //if (!(i % 16))fprintf(fout, "\n");
            i++;
            int rot = 0;
            bool is_duplicate = false;
            int j = 0;
            for (j = 0; j < 256; j++) { //look for a match in E2 infile
                is_duplicate = false;

                for (int k = 0; k < 4; k++) { //rotate E2 piece
                    bool same = true;
                    for (int l = 0; l < 4; l++) { //match each edge
                        int a = piece.edges[l];
                        int b = infile[j][((k + l) % 4) + 1];
                        if (a != b) {
                            same = false;
                            break;
                        }
                    }
                    if (same) {
                        is_duplicate = true;//Good! A match
						rot = k | 4; // rotation in bits 0, 1 and bit 2 is set if the piece is a duplicate
                        break;
                    }
                }
                if (is_duplicate)break;
            }
            if (is_duplicate)fprintf(fout, "%c%c", j,rot);
            else fprintf(fout, "%c%c",0,0);
        }
    }
    //fprintf(fout, "\n");

	fclose(fout);
}

void save_board_and_pieces(void) {
//    char filename[64];
//    sprintf_s(filename, "savesolved%d-%d.txt", t, walk);
    FILE* fout = stdout;
//    fopen_s(&fout,filename, "wt");
//    if (fout == NULL) {
//        printf("no save solved file\n");
//        return;
//    }
//
    int edges[4] = { 0 };
    int i = 0;

    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            Piece piece;
            piece.edges[0] = (y == 0) ? 0 :
                h_best_vp[x + (y - 1) * 16];
            piece.edges[1] = (x == 16 - 1) ? 0 :
                h_best_hp[x + y * (16 - 1)];
            piece.edges[2] = (y == 16 - 1) ? 0 :
                h_best_vp[x + y * 16];
            piece.edges[3] = (x == 0) ? 0 :
                h_best_hp[x - 1 + y * (16 - 1)];

            if (!(i % 16))fprintf(fout, "\n");
            i++;
            int rot = 0;
            bool is_duplicate = false;
            int j = 0;
            for (j = 0; j < 256; j++) { //look for a match in E2 infile
                is_duplicate = false;

                for (int k = 0; k < 4; k++) { //rotate E2 piece
                    bool same = true;
                    for (int l = 0; l < 4; l++) { //match each edge
                        int a = piece.edges[l];
                        int b = infile[j][((k + l) % 4) + 1];
                        if (a != b) {
                            same = false;
                            break;
                        }
                    }
                    if (same) {
                        is_duplicate = true;//Good! A match
                        break;
                    }
                }
                if (is_duplicate)break;
            }
            if (is_duplicate)fprintf(fout, "%3d ",j+1);
            else fprintf(fout, "    ");
        }
    }
        //
//    fprintf(fout, "\n");
//
//    show_hints(fout, state);
//
//    edge_print(fout, state);
//
//    piece_count = 0;
//
//    fprintf(fout, "\nGenerated Pieces:\n\n");
//    //		Piece pieces[NUM_PIECES];
//
//    fprintf(fout, "\nRotated Pieces:\n\n");
//    //		Piece pieces[NUM_PIECES];
//    piece_count = 0;
//    int i, j, k, l;
//    int sorting[256][6];
//    for (int y = 0; y < 16; y++) {
//        for (int x = 0; x < 16; x++) {
//            Piece piece;
//            int a, b, c, d;
//            int sort=1;
//            if (piece_count == 240) {
//                a = 0;
//            }
//            a = piece.edges[0] = (y == 0) ? 0 :
//                d_vp[x + (y - 1) * 16];
//            b = piece.edges[1] = (x == 16 - 1) ? 0 :
//                d_hp[x + y * (16 - 1)];
//            c = piece.edges[2] = (y == 16 - 1) ? 0 :
//                d_vp[x + y * 16];
//            d = piece.edges[3] = (x == 0) ? 0 :
//                d_hp[x - 1 + y * (16 - 1)];
//
//            long int abcd = a * 1000000 + b * 10000 + c * 100 + d;
//            long int bcda = b * 1000000 + c * 10000 + d * 100 + a;
//            long int cdab = c * 1000000 + d * 10000 + a * 100 + b;
//            long int dabc = d * 1000000 + a * 10000 + b * 100 + c;
//
//            if (abcd < bcda && abcd < cdab && abcd < dabc)sort = 1;
//            if (bcda < abcd && bcda < cdab && bcda < dabc)sort = 2;
//            if (cdab < bcda && cdab < abcd && cdab < dabc)sort = 3;
//            if (dabc < bcda && dabc < cdab && dabc < abcd)sort = 4;
//            switch (sort) {
//            case 1:i = a; j = b; k = c; l = d; break;
//            case 2:i = b; j = c; k = d; l = a; break;
//            case 3:i = c; j = d; k = a; l = b; break;
//            case 4:i = d; j = a; k = b; l = c; break;
//            }
//
//            sorting[piece_count][0] = i;
//            sorting[piece_count][1] = j;
//            sorting[piece_count][2] = k;
//            sorting[piece_count][3] = l;
//            sorting[piece_count][4] = i * 1000000 + j * 10000 + k * 100 + l;
//            sorting[piece_count][5] = piece_count;
//
//            if (piece_count % 8 == 0)fprintf(fout, "\n");
//            fprintf(fout, "{%2d,%2d,%2d,%2d,%2d},", piece_count, i, j, k, l);
//            piece_count++;
//
////            pieces[piece_count++] = piece;
//        }
//    }
//    // now sort the array
//    for (int ii = 0; ii < 256; ii++) {
//        int min = ii;
//        for (int jj = ii + 1; jj < 256; jj++) {
//            if (sorting[jj][4] < sorting[min][4])min = jj;
//        }
//        for (int kk = 0; kk < 6; kk++) {
//            int temp = sorting[min][kk];
//            sorting[min][kk] = sorting[ii][kk];
//            sorting[ii][kk] = temp;
//        }
//    }
//    for (int ii = 0; ii < 256; ii++) {
//        if (ii % 1 == 0)fprintf(fout, "\n");
//        fprintf(fout, "{%d,%d,%d,%d,%d,%d},", ii, sorting[ii][0], sorting[ii][1], sorting[ii][2], sorting[ii][3], sorting[ii][5]);
//    }
//
    //fclose(fout);
}
void print_state(BoardState* state) {
    printf("[%d %10.8f] ", state->iterations_without_improvement, state->current_temperature);
    printf("(%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d -  ",
        state->duplicate_count, state->symmetry_count, state->border_count, state->triple_count,
        state->opposites_count,
        state->inner_opposites_count,
        state->border_opposites_count,
        state->pairs_count, state->inner_border_count,
        state->hint_count, state->corners_count);
    for (int ii = 0; ii < 10; ii++)printf("%d,", state->edge_count[ii]);
    printf(" - ");
    for (int ii = 10; ii < EDGE_COUNT; ii++)printf("%d,", state->edge_count[ii]);
    //for (int ii = 0; ii < 4; ii++)printf("%d,", getPieceEdgeByIndex_cpu(state, state->Hint0, ii));// ->pieces[state->Hint0].edges[ii]);
    printf(" %o %d)\n", state->Order, state->total_score);
}

void save_record(BoardState *state,int t) {
    FILE* fout=NULL;
    fopen_s(&fout,"saverecord.txt", "at");
    if (fout == NULL) { printf("No saverecord file"); }
    fprintf(fout, "(%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d -  ",
        state->duplicate_count, state->symmetry_count, state->border_count, state->triple_count,
        state->opposites_count,
        state->inner_opposites_count,
        state->border_opposites_count,
        state->pairs_count, state->inner_border_count,
        state->hint_count, state->corners_count);
    for (int ii = 0; ii < EDGE_COUNT; ii++)fprintf(fout, "%d,", state->edge_count[ii]);

    fprintf(fout, ") %d - %d\n",t,state->total_score);
    fclose(fout);
}

