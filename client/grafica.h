//
// Created by rzv on 10/19/26.
//

#ifndef X_SI_0_GRAFICA_H
#define X_SI_0_GRAFICA_H

#include "comun.h"

void start_visual_interface();
void stop_visual_interface();
void wait_connecting_message();
void game_init(char symbol);
void status_message(const char *msg);
void draw_table(char t[3][3]);
void get_player_move(int *line, int *col);
void end_game_handler(GameStatus match);

#endif //X_SI_0_GRAFICA_H