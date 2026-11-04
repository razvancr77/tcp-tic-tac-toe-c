//
// Created by rzv on 10/19/26.
//

#include "game.h"

#include <string.h>
#include <sys/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "comun.h"


void init_table(char t[3][3]) {
    for (int i=0;i<3;i++)
        for (int j=0;j<3;j++)
            t[i][j] = '*';
}

int check_move(char table[3][3], int l, int c) {
    if (l < 0 || l > 2 || c < 0 || c > 2)
        return -1;
    //mutarea e in tabla
    return table[l][c] == '*';
}

int choose_move(int fd_move, int fd_wait, char s, Packet *pachet) {
    //unul alege, celalalt asteapta
    pachet->status = STATUS_ON_GOING;
    pachet->type = OPPONENT_TURN;
    send(fd_wait, pachet, sizeof(Packet), 0);//trimitem pachet sa astepte celalalt

    pachet->type = UPDATE_TABLE;
    send(fd_move, pachet, sizeof(Packet), 0);

    pachet->type = YOUR_ROUND;
    send(fd_move, pachet, sizeof(Packet), 0);//pachet sa aleaga mutarea

    // acum asteptam mutarea
    int move_not_approved = 1;
    while (move_not_approved) {
        //aici primim mutarea
        if (recv(fd_move, pachet, sizeof(Packet), 0) <= 0) {
            //s-a inchis conexiunea
            printf("One player has disconnected. Closing the app...\n");
            pachet->status = STATUS_OPPONENT_DISCONECTED;
            pachet->type = END_GAME;
            send(fd_wait, pachet, sizeof(SOCK_PACKET), 0);
            return -1;
        }
        //aici am citit mutarea clientului si trebuie validata
        int valid  = check_move(pachet->table, pachet->line, pachet->col);
        if (valid < 1) {//e ori ocupat ori in afara limitelor(MUTARE INVALIDA)
            if (valid == -1)
                strcpy(pachet->info_text, "Out of table bounds!");
            else
                strcpy(pachet->info_text, "Already chosen!");
            pachet->type = INVALID_MOVE;
            pachet->status = STATUS_ON_GOING;
            send(fd_move, pachet, sizeof(Packet), 0);//trimitem pachet ca nu e corecta mutarea
            sleep(2);

            //!!
            pachet->type = UPDATE_TABLE;
            send(fd_move, pachet, sizeof(Packet), 0);

            //trebuie sa ii spunem din nou sa aleaga
            pachet->type = YOUR_ROUND;
            send(fd_move, pachet, sizeof(Packet), 0);//trimitem pachet ca trebuie sa aleaga o mutare
        }
        else
            move_not_approved = 0;
    }
    //mutare valida
    pachet->table[pachet->line][pachet->col] = s;
    pachet->type = UPDATE_TABLE;
    //update la clientul 1
    send(fd_move, pachet, sizeof(Packet), 0);

    //update la clientul 2
    send(fd_wait, pachet, sizeof(Packet), 0);
    return 0;
}

int win(char t[3][3], char s) {
    return (t[0][0] == s && t[0][1] == s && t[0][2] == s) || (t[2][2] == s && t[1][2] == s && t[0][2] == s) || (t[2][0] == s && t[2][1] == s && t[2][2] == s) || (t[0][0] == s && t[1][0] == s && t[2][0] == s) || (t[0][0] == s && t[1][1] == s && t[2][2] == s) || (t[2][0] == s && t[1][1] == s && t[0][2] == s) || (t[0][1] == s && t[1][1] == s && t[2][1] == s) || (t[1][0] == s && t[1][1] == s && t[1][2] == s);
}

int still_to_go(char t[3][3]) {
    for (int i=0;i<3;i++)
        for (int j=0;j<3;j++)
            if (t[i][j] == '*')
                return 1;
    return 0;
}

int game_over(char t[3][3]) {
    //castiga X
    if (win(t,'X'))//castiga X
        return 2;
    if (win(t,'O'))//castiga O
        return 3;
    if (still_to_go(t))
        return 0;//mai e de jucat
    return 1;//daca e remiza va returna 1
}
