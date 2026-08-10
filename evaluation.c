#include "bitboard.h"

typedef struct {
    int mg;
    int eg;
} Score;

const uint64_t file_masks[8] = {
    0x0101010101010101ULL, 0x0101010101010101ULL << 1, 0x0101010101010101ULL << 2, 0x0101010101010101ULL << 3, 0x0101010101010101ULL << 4, 0x0101010101010101ULL << 5, 0x0101010101010101ULL << 6, 0x0101010101010101ULL << 7
};

const Score pesto_table[6][64] = {

    {
        { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}, // a1-h1
        {-13, 0}, {-5,  5}, {-6,  9}, {-10, 8}, {-10, 8}, {-6,  9}, {-5,  5}, {-13,  0}, // a2-h2
        {-11,20}, { 4, 20}, {-3, 23}, {-4, 27}, {-4, 27}, {-3, 23}, { 4, 20}, {-11,20}, // a3-h3
        {-14,24}, {-2, 38}, {-2, 40}, { 20, 48}, { 20, 48}, {-2, 40}, {-2, 38}, {-14,24}, // a4-h4
        {-8, 41}, { 6, 57}, { 7, 62}, {18, 67}, {18, 67}, { 7, 62}, { 6, 57}, {-8, 41}, // a5-h5
        { 6, 82}, {32,100}, {39,105}, {65,110}, {65,110}, {39,105}, {32,100}, { 6, 82}, // a6-h6
        {98,178}, {134,195}, {147,203}, {180,210}, {180,210}, {147,203}, {134,195}, {98,178}, // a7-h7
        { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}, { 0,  0}  // a8-h8
    },

    {
        {-169,-110}, {-96,-80}, {-46,-56}, {-16,-46}, {-16,-46}, {-46,-56}, {-96,-80}, {-169,-110},
        {-41, -54}, {-24,-39}, { -8,-25}, {  4,-19}, {  4,-19}, { -8,-25}, {-24,-39}, {-41, -54},
        {-19, -29}, {  7,-11}, { 24,  7}, { 35, 19}, { 35, 19}, { 24,  7}, {  7,-11}, {-19, -29},
        {-10, -21}, { 18,  5}, { 38, 24}, { 48, 38}, { 48, 38}, { 38, 24}, { 18,  5}, {-10, -21},
        {-11, -15}, { 27, 10}, { 50, 31}, { 63, 44}, { 63, 44}, { 50, 31}, { 27, 10}, {-11, -15},
        {-21, -22}, { 19,  4}, { 53, 24}, { 65, 34}, { 65, 34}, { 53, 24}, { 19,  4}, {-21, -22},
        {-73, -41}, {-35,-19}, { 12,  3}, { 33, 14}, { 33, 14}, { 12,  3}, {-35,-19}, {-73, -41},
        {-167,-105}, {-89,-74}, {-34,-51}, {-17,-42}, {-17,-42}, {-34,-51}, {-89,-74}, {-167,-105}
    },

    {
        {-33,-36}, {-12,-25}, {-14,-21}, {-21,-20}, {-21,-20}, {-14,-21}, {-12,-25}, {-33,-36},
        {-25,-26}, {-12,-18}, { -2,-10}, { -2, -5}, { -2, -5}, { -2,-10}, {-12,-18}, {-25,-26},
        {-17,-19}, { -3, -7}, {  9,  5}, { 17, 15}, { 17, 15}, {  9,  5}, { -3, -7}, {-17,-19},
        { -8,-10}, {  5,  2}, { 23, 12}, { 36, 23}, { 36, 23}, { 23, 12}, {  5,  2}, { -8,-10},
        { -7, -4}, { 11,  9}, { 24, 21}, { 38, 29}, { 38, 29}, { 24, 21}, { 11,  9}, { -7, -4},
        { -7, -4}, { 13, 11}, { 13, 14}, { 25, 23}, { 25, 23}, { 13, 14}, { 13, 11}, { -7, -4},
        {-23,-18}, {  7,  0}, { 13,  1}, {  0,  4}, {  0,  4}, { 13,  1}, {  7,  0}, {-23,-18},
        {-29,-45}, {  4,-13}, {-12,-15}, {-22,-19}, {-22,-19}, {-12,-15}, {  4,-13}, {-29,-45}
    },

    {
        {-16,-22}, {-12,-16}, { -9,-11}, { -5, -4}, { -5, -4}, { -9,-11}, {-12,-16}, {-16,-22},
        {-24,-24}, {-21,-18}, {-17,-11}, {-21, -3}, {-21, -3}, {-17,-11}, {-21,-18}, {-24,-24},
        {-21,-26}, {-18,-18}, {-21,-10}, {-26,  0}, {-26,  0}, {-21,-10}, {-18,-18}, {-21,-26},
        {-15,-20}, {-13,-12}, {-18, -1}, {-23,  9}, {-23,  9}, {-18, -1}, {-13,-12}, {-15,-20},
        { -5,-11}, { -3, -2}, { -9,  8}, {-15, 18}, {-15, 18}, { -9,  8}, { -3, -2}, { -5,-11},
        { 12,  3}, { 15, 12}, {  1, 21}, { -4, 30}, { -4, 30}, {  1, 21}, { 15, 12}, { 12,  3},
        { 34, 15}, { 38, 25}, { 26, 33}, { 21, 44}, { 21, 44}, { 26, 33}, { 38, 25}, { 34, 15},
        { 18, -3}, { 22, 10}, { 11, 14}, {  7, 24}, {  7, 24}, { 11, 14}, { 22, 10}, { 18, -3}
    },

    {
        {-10,-33}, { -6,-24}, { -4,-15}, { -6, -6}, { -6, -6}, { -4,-15}, { -6,-24}, {-10,-33},
        { -9,-26}, { -7,-19}, { -4, -8}, { -5,  1}, { -5,  1}, { -4, -8}, { -7,-19}, { -9,-26},
        { -7,-18}, { -5,-11}, { -2,  3}, { -1, 14}, { -1, 14}, { -2,  3}, { -5,-11}, { -7,-18},
        { -5,-11}, { -4,  1}, {  3, 20}, {  4, 35}, {  4, 35}, {  3, 20}, { -4,  1}, { -5,-11},
        { -3, -7}, {  0,  6}, {  8, 24}, { 10, 39}, { 10, 39}, {  8, 24}, {  0,  6}, { -3, -7},
        { -3,-12}, {  6,  4}, { 12, 19}, { 10, 29}, { 10, 29}, { 12, 19}, {  6,  4}, { -3,-12},
        { -5,-19}, {  7, -2}, {  0, 11}, {  8, 17}, {  8, 17}, {  0, 11}, {  7, -2}, { -5,-19},
        {-12,-35}, { -4,-22}, { -4,-13}, {  7, -4}, {  7, -4}, { -4,-13}, { -4,-22}, {-12,-35}
    },

    {
        {  15,-34}, { 26, -5}, { 12,  5}, { -7, 10}, { -7, 10}, { 12,  5}, { 26, -5}, {  15,-34},
        {-26,  5}, { -4, 25}, { -5, 34}, { -9, 36}, { -9, 36}, { -5, 34}, { -4, 25}, {-26,  5},
        {-41, -5}, {-19, 13}, {-16, 21}, {-23, 24}, {-23, 24}, {-16, 21}, {-19, 13}, {-41, -5},
        {-47,-16}, {-23, -1}, {-21,  7}, {-27,  9}, {-27,  9}, {-21,  7}, {-23, -1}, {-47,-16},
        {-40,-25}, {-15,-10}, {-12, -4}, {-17, -3}, {-17, -3}, {-12, -4}, {-15,-10}, {-40,-25},
        {-36,-36}, { -7,-18}, { -1,-13}, { -8,-13}, { -8,-13}, { -1,-13}, { -7,-18}, {-36,-36},
        {-42,-51}, {-14,-29}, {-10,-24}, {-18,-24}, {-18,-24}, {-10,-24}, {-14,-29}, {-42,-51},
        {-40,-73}, {-15,-45}, {-10,-38}, {-22,-37}, {-22,-37}, {-15,-38}, {-35,-45}, {-40,-73}
    }
};


static const int game_phase_score[12] = {
    0, 1, 1, 2, 4, 0,
    0, 1, 1, 2, 4, 0
};

const int mg_value[6] = {100, 320, 330, 500, 900, 20000};
const int eg_value[6] = {170, 300, 330, 500, 950, 20000};

int count_doubled_pawns(const Board *board) {
    int penalty = 0;
    Bitboard pawns = board->bitboards[(board->side == WHITE) ? P : p];

    for(int col = 0; col < 8; col++) {
        Bitboard file_mask = 0x0101010101010101ULL << col;
        int pawns_on_file = __builtin_popcountll(pawns & file_mask);

        if(pawns_on_file > 1) {
            penalty -= (pawns_on_file - 1) * 15;
        }
    }
    return penalty;
}

int count_isolated_pawns(const Board *board) {
    int penalty = 0;
    Bitboard pawns = board->bitboards[(board->side == WHITE) ? P : p];

    for(int col = 0; col < 8; col++) {
        Bitboard file_mask = 0x0101010101010101ULL << col; // FILE_A = 0x0101010101010101ULL
        if(pawns & file_mask) {
            Bitboard adjacent_files = 0ULL;
            if(col > 0) adjacent_files |= (0x0101010101010101ULL << (col - 1));
            if(col < 7) adjacent_files |= (0x0101010101010101ULL << (col + 1));

            if(!(pawns & adjacent_files)) {
                penalty -= 15;
            }
        }
    }
    return penalty;
}

int evaluate_center_control(const Board *board) {
    int eval = 0;

    if(GET_BIT(board->bitboards[P], d4)) eval += 20;
    if(GET_BIT(board->bitboards[P], e4)) eval += 20;
    if(GET_BIT(board->bitboards[P], c4)) eval += 16;
    if(GET_BIT(board->bitboards[P], f4)) eval += 16;
    if(GET_BIT(board->bitboards[p], d5)) eval -= 24;
    if(GET_BIT(board->bitboards[p], e5)) eval -= 24;
    if(GET_BIT(board->bitboards[p], c5)) eval -= 16;
    if(GET_BIT(board->bitboards[p], f5)) eval -= 16;

    if(GET_BIT(board->bitboards[P], d3)) eval += 10;
    if(GET_BIT(board->bitboards[P], e3)) eval += 10;
    if(GET_BIT(board->bitboards[P], c3)) eval += 6;
    if(GET_BIT(board->bitboards[P], f3)) eval += 6;
    if(GET_BIT(board->bitboards[p], d6)) eval -= 10;
    if(GET_BIT(board->bitboards[p], e6)) eval -= 10;
    if(GET_BIT(board->bitboards[p], c6)) eval -= 6;
    if(GET_BIT(board->bitboards[p], f6)) eval -= 6;

    return eval;
}

int evaluate_king_safety(const Board *board) {
    int penalty = 0;

    int wk_sq = __builtin_ctzll(board->bitboards[K]);
    int wk_file = wk_sq % 8;
    int wk_rank = wk_sq / 8;

    if(wk_rank <= 1) {
        for(int f = wk_file - 1; f <= wk_file; f++) {
            if(f < 0 || f > 7) continue;
            Bitboard file_mask = file_masks[f];
            Bitboard shield = board->bitboards[P] & file_mask;

            if(!shield) {
                penalty -= 25;
            } else {
                int nearest_pawn_rank = __builtin_ctzll(shield) / 8;
                if(nearest_pawn_rank > wk_rank + 2) {
                    penalty -= 12;
                }
            }
        }
    }

    int bk_sq = __builtin_ctzll(board->bitboards[k]);
    int bk_file = bk_sq & 8;
    int bk_rank = bk_sq / 8;

    if(bk_rank >= 6) {
        for(int f = bk_file - 1; f <= bk_file; f++) {
            if(f < 0 || f > 7) continue;
            Bitboard file_mask = file_masks[f];
            Bitboard shield = board->bitboards[p] & file_mask;

            if(!shield) {
                penalty += 25;
            } else {
                int nearest_pawn_rank = __builtin_ctzll(shield);
                nearest_pawn_rank /= 8;
                if(nearest_pawn_rank < bk_rank - 2) {
                    penalty += 12;
                }
            }
        }
    }
    return penalty;
}

int evaluation(const Board *board) {
    int mg_score = 0;
    int eg_score = 0;
    int game_phase = 0;

    for(int piece = P; piece <= K; piece++) {
        Bitboard bb = board->bitboards[piece];
        while(bb) {
            int sq = __builtin_ctzll(bb);

            mg_score += mg_value[piece] + pesto_table[piece][sq].mg;
            eg_score += eg_value[piece] + pesto_table[piece][sq].eg;
            game_phase += game_phase_score[piece];

            bb &= bb - 1;
        }
    }
    for(int piece = p; piece <= k; piece++) {
        Bitboard bb = board->bitboards[piece];
        while(bb) {
            int sq = __builtin_ctzll(bb);
            int piece_type = piece - 6;

            int flip_sq = sq ^ 56;

            mg_score -= (mg_value[piece_type] + pesto_table[piece_type][flip_sq].mg);
            eg_score -= (eg_value[piece_type] + pesto_table[piece_type][flip_sq].eg);
            game_phase += game_phase_score[piece_type];

            bb &= bb - 1;
        }
    }

    if(game_phase > 24) game_phase = 24;

    mg_score += evaluate_king_safety(board);

    int mg_weight = game_phase;
    int eg_weight = 24 - game_phase;
    int eval = (mg_score * mg_weight + eg_score * eg_weight) / 24;
    eval += evaluate_center_control(board);
    eval += count_doubled_pawns(board);
    eval += count_isolated_pawns(board);

    return eval;
}