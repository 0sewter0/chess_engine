#include <stdio.h>
#include <time.h>
#include "bitboard.h"
#include "move_generator.h"
#include "search.h"

const char *bench_positions[] = {
    "r3k2r/p1pp1ppp/ba8/1p6/1B6/2N5/PPP2PPP/R3K2R w KQkq - 0 1",
    "r1bqk2r/pp1ppp1p/2n2np1/8/2B1P3/2P2N2/P4PPP/R1BQ1RK1 b kq - 0 1",
    "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
    "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"
};

void run(int depth) {
    uint64_t total_nodes = 0;
    clock_t start = clock();

    for(int i = 0; i < 4; i++) {
        Board board;
        SearchInfo info;
        info.max_depth = depth;
        info.nodes = 0;
        info.stopped = 0;
        info.use_time = 0;
        info.hard_limit = 1000000.0;
        info.start_time = 0;

        parse_fen(bench_positions[i], &board);

        search_position(&board, &info);

        total_nodes += info.nodes;
        printf("\n");
    }
    clock_t end = clock();
    double spent_time = (double)(end - start) / CLOCKS_PER_SEC;
    uint64_t nps = (spent_time > 0) ? (uint64_t)(total_nodes / spent_time) : 0;

    printf("\n Results \n");
    printf("Time: %.3f sec\n", spent_time);
    printf("Total nodes: %llu\n", total_nodes);
    printf("Baseline nps: %llu nodes/sec\n", nps);
}