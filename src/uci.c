#include "bitboard.h"
#include "search.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include "move_generator.h"

#define START_POS "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

void parse_position(Board *board, char *command) {
    command += 9;

    if(strncmp(command, "startpos", 8) == 0) {
        board->history_ply = 0;
        parse_fen(START_POS, board);
    } else if(strncmp(command, "fen", 3) == 0) {
        command += 4;
        parse_fen(command, board);
    }

    char *moves_ptr = strstr(command, "moves ");
    if(moves_ptr != NULL) {
        moves_ptr += 6;

        char *token = strtok(moves_ptr, " \n");
        while(token != NULL) {
            uint32_t move = parse_move(token, board);
            if(move != 0) {
                Undo undo;
                make_move(board, move, &undo);
            }
            token = strtok(NULL, " \n");
        }
    }
}

void parse_go(Board *board, char *command) {
    SearchInfo info = {0};
    info.start_time = clock();
    info.max_depth = 64;

    int wtime=0, btime=0, winc=0, binc=0, movestogo=0, movetime=-1;
    char *ptr;
    if((ptr = strstr(command, "wtime"))) wtime = atoi(ptr + 6);
    if((ptr = strstr(command, "btime"))) btime = atoi(ptr + 6);
    if((ptr = strstr(command, "winc"))) winc = atoi(ptr + 5);
    if((ptr = strstr(command, "binc"))) binc = atoi(ptr + 5);
    if((ptr = strstr(command, "movestogo"))) movestogo = atoi(ptr + 10);
    if((ptr = strstr(command, "movetime"))) movetime = atoi(ptr + 9);
    if((ptr = strstr(command, "depth"))) {
        info.max_depth = atoi(ptr + 6);
        info.use_time = 0;
    } else if(movetime > 0) {
        info.use_time = 1;
        info.hard_limit = (movetime - 30) / 1000.0;
        if(info.hard_limit < 0.01) info.hard_limit = 0.01;
        info.soft_limit = info.hard_limit;
    } else if(wtime > 0 || btime > 0) {
        info.use_time = 1;
        int my_time = (board->side == WHITE) ? wtime : btime;
        int my_inc = (board->side == WHITE) ? winc : binc;
        int mtg = movestogo > 0 ? movestogo : 30;
        
        double base_time = (my_time / (double)mtg + my_inc * 0.75) / 1000.0;

        double max_safe = (my_time - 50) / 1000.0;
        if(max_safe < 0.01) max_safe = 0.01;

        info.hard_limit = base_time * 1.5;
        if(info.hard_limit > max_safe * 0.8) info.hard_limit = max_safe * 0.8;

        info.soft_limit = base_time * 0.6;
        if(info.soft_limit > info.hard_limit) info.soft_limit = info.hard_limit;
    }
    fprintf(stderr, "DEBUG wtime=%d btime=%d movestogo=%d time_limit=%.3f\n", wtime, btime, movestogo, info.hard_limit);
    fflush(stderr);

    uint32_t best_move = search_position(board, &info);
    printf("bestmove ");
    print_move(best_move);
    printf("\n");
    fflush(stdout);
}

void uci_loop() {
    setbuf(stdin, NULL);
    setbuf(stdout, NULL);

    Board board;
    init_board(&board);
    
    char line[65556];

    while(1) {
        if(!fgets(line, sizeof(line), stdin)) break;

        if(strncmp(line, "uci", 3) == 0) {
            printf("id name SRZEngine\n");
            printf("id author Sewter\n");
            printf("uciok\n");
        }
        else if(strncmp(line, "isready", 7) == 0) {
            printf("readyok\n");
        }
        else if(strncmp(line, "ucinewgame", 10) == 0) {
            init_board(&board);
            clear_tt();
            clear_km();
        }
        else if(strncmp(line, "position", 8) == 0) {
            parse_position(&board, line);
        }
        else if(strncmp(line, "go", 2) == 0) {
            parse_go(&board, line);
        }
        else if(strncmp(line, "quit", 4) == 0) {
            break;
        }
        fflush(stdout);
    }
}