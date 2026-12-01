#include "bitboard.h"
#include "move.h"
#include <time.h>
#include "move_generator.h"
#include "evaluation.h"
#include "search.h"
#include <stdlib.h>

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
    if(elapsed > info->hard_limit) info->stopped = 1;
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
    int scores[256];
    for(int i = 0; i < move_list->count; i++) {
       scores[i] = score_move(board, move_list->moves[i], tt_move, ply);
    }

    for(int i = 1; i < move_list->count; i++) {
        uint32_t curr_move = move_list->moves[i];
        int curr_score = scores[i];
        int j = i;

        while(j > 0 && scores[j - 1] < curr_score) {
            move_list->moves[j] = move_list->moves[j - 1];
            scores[j] = scores[j - 1];
            j--;
        }
        move_list->moves[j] = curr_move;
        scores[j] = curr_score;
    }
}

int score_move(Board *board, uint32_t move, uint32_t tt_move, int ply) {
    if(move == tt_move && tt_move != 0) {
        return 1000000;
    }

    if(get_move_capture(move)) {
        int attacker = get_move_piece(move) % 6;
        int victim = 0;

        if(!get_move_enpassant(move)) {
            int target_sq = get_move_target(move);

            int start_piece = (board->side == WHITE) ? p : P;
            int end_piece = (board->side == WHITE) ? k : K;
            for(int piece = start_piece; piece <= end_piece; piece++) {
                if(GET_BIT(board->bitboards[piece], target_sq)) {
                    victim = piece % 6;
                    break;
                }
            }
        }
        return 100000 + mvv_lva[attacker][victim];
    }

    if(move == killer_moves[0][ply]) return 9000;
    if(move == killer_moves[1][ply]) return 8000;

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

int alpha_beta(Board *board, int depth, int alpha, int beta, int ply, SearchInfo *info, int can_null) {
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

    Bitboard non_pawn_material = (board->side == WHITE) ? (board->bitboards[N] | board->bitboards[B] | board->bitboards[R] | board->bitboards[Q])
    : (board->bitboards[n] | board->bitboards[b] | board->bitboards[r] | board->bitboards[q]);

    int in_check = is_in_check(board);
    
    if(can_null && !in_check && depth >= 3 && ply > 0 && non_pawn_material) {
        int Red = (depth >= 6) ? 3 : 2;

        int old_ep = board->enpassant;
        uint64_t old_hash = board->hash_key;

        board->side ^= 1;
        board->hash_key ^= side_key;
        if(board->enpassant != no_sq) {
            board->hash_key ^= enpassant_keys[board->enpassant];
            board->enpassant = no_sq;
        }

        int null_score = -alpha_beta(board, depth - 1 - Red, -beta, -beta + 1, ply + 1, info, 0);

        board->side ^= 1;
        board->enpassant = old_ep;
        board->hash_key = old_hash;

        if(info->stopped) return 0;
        if(null_score >= beta) {
            return beta;
        }
    }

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
        uint32_t move = move_list.moves[i];
        Undo undo;
        undo.castle = board->castle;
        undo.enpassant = board->enpassant;

        if(!make_move(board, move_list.moves[i], &undo)) continue;

        legal_moves++;
        int gives_check = is_in_check(board);
        int extension = (gives_check && ply < MAX_PLY - 1) ? 1 : 0;
        int new_depth = depth - 1 + extension;

        int score;
        if(legal_moves == 1) {
            score = -alpha_beta(board, new_depth, -beta, -alpha, ply+1, info, 1);
        } else {
            int is_tactical = get_move_capture(move) || get_move_promoted(move) || in_check || gives_check;

            if(depth >= 3 && legal_moves >= 4 && !is_tactical) {
                int reduction = 1;
                if(depth >= 6 && legal_moves >= 8) reduction = 2;

                int reduction_depth = new_depth - reduction;
                if(reduction_depth < 1) reduction_depth = 1;

                score = -alpha_beta(board, reduction_depth, -alpha - 1, -alpha, ply + 1, info, 1);

                if(score > alpha) {
                    score = -alpha_beta(board, new_depth, -alpha - 1, -alpha, ply + 1, info, 1);
                }
            } else {
                score = -alpha_beta(board, new_depth, -alpha - 1, -alpha, ply + 1, info, 1);
            }

            if(score > alpha && score < beta) {
                score = -alpha_beta(board, new_depth, -beta, -alpha, ply + 1, info, 1);
            }
        }
        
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
    int prev_score = 0;
    int stability = 0;

    for(int depth = 1; depth <= info->max_depth; depth++) {
        int alpha = -INF, beta = INF;
        int window = 30;

        if(depth >= 4) {
            alpha = prev_score - window;
            beta = prev_score + window;
        }

        uint32_t iter_best = 0;
        int iter_score = -INF;
        int legal_moves = 0;


        while(1) {
            moves move_list;
            generate_moves(board, &move_list);
            order_moves(board, &move_list, best_move, 0);

            iter_best = 0;
            iter_score = -INF;
            legal_moves = 0;
            int curr_alpha = alpha;

            for(int i = 0; i < move_list.count; i++) {
                Undo undo;
                undo.castle = board->castle;
                undo.enpassant = board->enpassant;
                if(!make_move(board, move_list.moves[i], &undo)) continue;

                legal_moves++;
                int score =  -alpha_beta(board, depth - 1, -beta, -curr_alpha, 1, info, 1);
                unmake_move(board, move_list.moves[i], &undo);

                if(info->stopped) break;

                if(score > iter_score) {
                    iter_score = score;
                    iter_best = move_list.moves[i];
                }
                if(score > curr_alpha) {
                    curr_alpha = score;
                }
            }
            if(info->stopped) break;
        
            if(iter_score <= alpha && alpha > -INF) {
                alpha = -INF;
            } else if(iter_score >= beta && beta < INF) {
                beta = INF;
            } else {
                break;
            }
        }

        if(info->stopped) break;

        if(depth > 1 && iter_best == best_move && abs(iter_score - prev_score) < 30) {
            stability++;
        } else {
            stability = 0;
        }
        best_move = iter_best;
        prev_score = iter_score;

        printf("info depth %d score cp %d nodes %ld\n", depth, iter_score, info->nodes);

        if(info->use_time && depth == 1 && legal_moves == 1) {
            break;
        }

        if(info->use_time) {
            double elapsed = (double)(clock() - info->start_time) / CLOCKS_PER_SEC;
            double effective_soft = info->soft_limit;

            if(stability >= 4) {
                effective_soft *= 0.5;
            }
            if(elapsed >= effective_soft) {
                break;
            }
        }
    }
    if(best_move == 0) {
        moves fallback;
        generate_moves(board, &fallback);
        for(int i = 0; i < fallback.count; i++) {
            Undo u = { .castle = board->castle, .enpassant = board->enpassant };
            if(make_move(board, fallback.moves[i], &u)) {
                unmake_move(board, fallback.moves[i], &u);
                best_move = fallback.moves[i];
                break;
            }
        }
    }
    return best_move;
}