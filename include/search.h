#ifndef SEARCH_H
#define SEARCH_H

#include "bitboard.h"
#include "move.h"
#include <time.h>

typedef struct {
    clock_t start_time;
    double hard_limit;
    double soft_limit;
    long nodes;
    int stopped;
    int use_time;
    int max_depth;
} SearchInfo;

int alpha_beta(Board *board, int depth, int alpha, int beta, int ply, SearchInfo *info, int can_null);
uint32_t search_position(Board *board, SearchInfo *info);
int score_move(Board *board, uint32_t move, uint32_t tt_move, int ply);
int evaluate_position(Board *board);
int qsearch(Board *board, int alpha, int beta, SearchInfo *info, int ply);
void clear_km();

#endif