#include <stdio.h>
#include <tchar.h>
#include <stdbool.h>
#include "Claude428.h"
#include "cuda_runtime.h"
#include "device_launch_parameters.h"

extern int infile[256][5];







int matchE2( int t,BoardState *state){
	//char filename[64];
	//int k, l, count = 0;
	//if (state->SaveFlag) {
	//	sprintf_s(filename, "savemap%d%d.txt", count - 1, t);
	//	FILE* fout = NULL;
	//	fopen_s(&fout, filename, "wt");

	//	if (fout == NULL) {
	//		printf("no save map file\n");
	//		return 0;
	//	}
	//	count = 1;
	//	for (int i = 0; i < 256; i++) {//walk through each of the cfile pieces
	//		int rot = 0;
	//		for (int j = 0; j < 256; j++) { //look for a match in E2 infile
	//			bool is_duplicate = false;

	//			for (k = 0; k < 4; k++) { //rotate E2 piece
	//				bool same = true;
	//				for (l = 0; l < 4; l++) { //match each edge
	//					int a = getPieceEdgeByIndex_cpu(state, i, l);// pieces[i].edges[l];//cfile[i][l + 1];
	//					int b = state->Map[infile[j][((k + l) % 4) + 1]];
	//					if (a != b) {
	//						same = false;
	//						break;
	//					}
	//				}
	//				if (same) {
	//					is_duplicate = true;//Good! A match
	//					//					printf("%2d %3d %3d %d, \n",count,i,j,k);
	//					fprintf(fout, "%2d %3d %3d %d, \n", count++, i, j, k);
	//					break;
	//				}
	//			}
	//		}
	//	}
	//	//        printf("\n");
	//	fclose(fout);
	//}
	//return count;
	return 0;
}



int claudeMap(int t, BoardState* state)
{
	int pool[] = { 0,1,2,3,4,5,8,9,11,12,13,15,16,17,18,20,21,22 };
	int available[23] = { 0 };
	int count = 0, total = 0;
	int piece_match[256] = { 0 };
	if (state->Printing == 1) { state->Printing++; show_hints(stdout, state); }

	//mapE2(state);

	return matchE2(t, state);
}
