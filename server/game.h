//
// Created by rzv on 10/19/26.
//

#ifndef X_SI_0_GAME_H
#define X_SI_0_GAME_H

#include "comun.h"

void init_table(char t[3][3]);
int player_disconnected(int fd);
int send_packet(int fd, MessageType msg, GameStatus st);
int check_move(char table[3][3], int l, int col);//-1 daca e mutare invalida 0 daca e valida
void choose_move(int fd_move, int fd_wait, char s);
#endif //X_SI_0_GAME_H