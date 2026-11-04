//
// Created by rzv on 10/19/26.
//

#ifndef X_SI_0_GAME_H
#define X_SI_0_GAME_H

#include "comun.h"
#include <netinet/in.h>

void init_table(char t[3][3]);
int check_move(char table[3][3], int l, int col);//-1 daca e mutare invalida 0 daca e valida
int choose_move(int fd_move, int fd_wait, char s, Packet *pachet);
int game_over(char table[3][3]);// 0=nu e gata, 1=remiza, 2= victorie X, 3 = victorie O
int win(char table[3][3], char symbol);
int still_to_go(char t[3][3]);


#endif //X_SI_0_GAME_H