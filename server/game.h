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
int game_over(char table[3][3]);// 0=nu e gata, 1=remiza, 2= victorie X, 3 = victorie O
int win(char table[3][3], char symbol);
int even(char table[3][3]);//0 = nu e remiza, 1 = e  remiza

#endif //X_SI_0_GAME_H