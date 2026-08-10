#include "bitboard.h"
#include "move.h"
#include <time.h>
#include "move_generator.h"
#include "evaluation.h"
#include "search.h"

#define INF 10000000
#define NO_HASH_ENTRY 100000
#define MATE_BOUND 1000000
#define MAX_PLY 64

static const int mvv_lva[6][6] = {
    {15, 25, 35, 45, 55, 0},
    {14, 24, 34, 44, 54, 0},
    {13, 23, 33, 43, 53, 0},
    {12, 22, 32, 42, 52, 0},
    {10, 20, 30, 40, 50, 0},
    { 0,  0,  0,  0,  0, 0}
};

uint32_t killer_moves[2][MAX_PLY];

void clear_km() {
    memset(killer_moves, 0, sizeof(killer_moves));
    return;
}

void check_time(SearchInfo *info) {
    if(!info->use_time) return;
    double elapsed = (double)(clock() - info->start_time) / CLOCKS_PER_SEC;
    if(elapsed > info->time_limit) info->stopped = 1;
}

int evaluate_position(Board *board) {
    int eval = evaluation(board);
    return (board->side == WHITE) ? eval : -eval;
}

int evaluate_mate(int depth) {
    return -MATE_BOUND + depth;
}

int is_mate_or_stalemate(Board *board, moves *move_list, int ply) {
    if(move_list->count == 0) {
        if(is_in_check(board)) {
            return -MATE_BOUND + ply;
        } else {
            return 0;
        }
    }
    return 1000000;
}

int is_repetition(Board *board) {
    for(int i = 0; i < board->history_ply - 1; i++) {
        if(board->hash_history[i] == board->hash_key) {
            return 1;
        }
    }
    return 0;
}

void order_moves(Board *board, moves *move_list, uint32_t tt_move, int ply) {
    for(int i = 1; i < move_list->count; i++) {
        uint32_t current = move_list->moves[i];
        int j = i;
        while(j > 0) {
            uint32_t prev = move_list->moves[j - 1];
            if(score_move(board, prev, tt_move, ply) >= score_move(board, current, tt_move, ply)) {
                break;
            }
            move_list->moves[j] = prev;
            j--;
        }
        move_list->moves[j] = current;
    }
}

int score_move(Board *board, uint32_t move, uint32_t tt_move, int ply) {
    if(move == tt_move && tt_move != 0) {
        return 1000000;
    }

    if(get_move_capture(move)) {
        return 20000 + mvv_lva[get_move_piece(move)][get_move_target(move)];
    }

    if(move == killer_moves[0][ply]) return 9000;
    if(move == killer_moves[1][ply]) return 8000;


    if(get_move_capture(move)) {
        int attacker = get_move_piece(move);
        int victim = -1;

        if(get_move_enpassant(move)) {
            victim = (board->side == WHITE) ? p : P;
        } else {
            for(int piece = P; piece <= k; piece++) {
                if(GET_BIT(board->bitboards[piece], get_move_target(move))) {
                    victim = piece;
                    break;
                }
            }
        }

        if(victim >= 0) {
            return 100000 + mvv_lva[attacker][victim];
        }
    }
    return 0;
}

int qsearch(Board *board, int alpha, int beta, SearchInfo *info, int ply) {
    info->nodes++;
    if((info->nodes & 2047) == 0) check_time(info);
    if(info->stopped) return 0;

    int stand_pat = evaluate_position(board);
    if(stand_pat >= beta) {
        return stand_pat;
    }
    if(stand_pat > alpha) {
        alpha = stand_pat;
    }

    moves move_list;
    generate_moves(board, &move_list);
    order_moves(board, &move_list, 0, ply);

    for(int i = 0; i < move_list.count; i++) {
        if(!get_move_capture(move_list.moves[i])) {
            continue;
        }

        Undo undo;
        undo.castle = board->castle;
        undo.enpassant = board->enpassant;

        if(!make_move(board, move_list.moves[i], &undo)) {
            continue;
        }

        int score = -qsearch(board, -beta, -alpha, info, ply);
        unmake_move(board, move_list.moves[i], &undo);

        if(score > alpha) {
            alpha = score;
            if(alpha >= beta) {
                break;
            }
        }
    }

    return alpha;
}

int alpha_beta(Board *board, int depth, int alpha, int beta, int ply, SearchInfo *info) {
    if(ply > 0 && is_repetition(board)) {
        return 0;
    }
    info->nodes++;
    if((info->nodes & 2047) == 0) check_time(info);
    if(info->stopped) return 0;

    uint32_t tt_move = 0;

    int tt_score = read_tt(board, depth, alpha, beta, &tt_move, ply);

    if(tt_score != -INF - 1) {
        return tt_score;
    }

    if(depth == 0) return qsearch(board, alpha, beta, info, ply);

    moves move_list;
    generate_moves(board, &move_list);

    int terminal = is_mate_or_stalemate(board, &move_list, ply);
    if(terminal != 1000000) {
        return terminal;
    }

    order_moves(board, &move_list, tt_move, ply);

    int hash_flag = HASH_ALPHA;
    uint32_t best_move = 0;
    int legal_moves = 0;

    for(int i = 0; i < move_list.count; i++) {
        Undo undo;
        undo.castle = board->castle;
        undo.enpassant = board->enpassant;

        if(!make_move(board, move_list.moves[i], &undo)) continue;

        legal_moves++;
        int in_check = is_in_check(board);
        int extension = (in_check && ply < MAX_PLY - 1) ? 1 : 0;

        int score = -alpha_beta(board, depth - 1 + extension, -beta, -alpha, ply + 1, info);
        unmake_move(board, move_list.moves[i], &undo);
        if(info->stopped) return 0;

        if(score >= beta) {
            if(!get_move_capture(move_list.moves[i])) {
                killer_moves[1][ply] = killer_moves[0][ply];
                killer_moves[0][ply] = move_list.moves[i];
            }
            write_tt(board, depth, score, HASH_BETA, move_list.moves[i], ply);
            return beta;
        }

        if(score > alpha) {
            hash_flag = HASH_EXACT;
            alpha = score;
            best_move = move_list.moves[i];
        }
    }

    if(legal_moves == 0) {
        if(is_in_check(board)) {
            return evaluate_mate(ply);
        }
        return 0;
    }
    write_tt(board, depth, alpha, hash_flag, best_move, ply);

    return alpha;
}

uint32_t search_position(Board *board, SearchInfo *info) {
    uint32_t best_move = 0;

    for(int depth = 1; depth <= info->max_depth; depth++) {
        moves move_list;
        generate_moves(board, &move_list);
        order_moves(board, &move_list, 0, 1);

        int alpha = -INF, beta = INF;
        uint32_t iter_best = 0;
        int iter_score = -INF;

        for(int i = 0; i < move_list.count; i++) {
            Undo undo;
            undo.castle = board->castle;
            undo.enpassant = board->enpassant;
            if(!make_move(board, move_list.moves[i], &undo)) continue;

            int score =  -alpha_beta(board, depth - 1, -beta, -alpha, 1, info);
            unmake_move(board, move_list.moves[i], &undo);

            if(info->stopped) break;

            if(score > iter_score) {
                iter_score = score;
                iter_best = move_list.moves[i];
            }
            if(score > alpha) alpha = score;
        }
        if(info->stopped) break;
        best_move = iter_best;
        printf("info depth %d score cp %d nodes %ld\n", depth, iter_score, info->nodes);
    }
    return best_move;
}