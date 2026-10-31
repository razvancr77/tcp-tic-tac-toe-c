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
#define BACKLOG_LENGTH 10//cati uitilizatori ii poate tine in coada de asteptare serverul fara sa dea eroare
int random_nr() {
    return rand()%2;//numarere posibile : 0 si 1
}

void errorFunction(const char *message) {
    perror(message);
    exit(1);
}

void free_memory(int *v, int fd1, int fd2) {
    close(fd1);
    close(fd2);
    free(v);
}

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
            printf("Jucatorul s-a deconectat, inchidem jocul.\n");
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


void setup_server_network(int *server_socket, struct sockaddr_in *server_address) {
    //Crearea socket-ului
    *server_socket = socket(AF_INET, SOCK_STREAM, 0);//TCP
    if (*server_socket < 0) {
        errorFunction("Eroare la crearea socket-ului de server");
    }

    // Prevenirea erorii "Address already in use" la reporniri rapide
    int opt = 1;
    if (setsockopt(*server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        errorFunction("Eroare la setarea optiunilor socket-ului");
    }

    // Pregatirea adresei si portului
    memset(server_address, 0, sizeof(struct sockaddr_in));
    server_address->sin_family = AF_INET;
    server_address->sin_addr.s_addr = INADDR_ANY; // Asculta pe orice adresa IP a masinii
    server_address->sin_port = htons(PORT_SERVER); // Setat la 8080 in comun.h

    //Legarea socket-ului (Bind)
    if (bind(*server_socket, (struct sockaddr *)server_address, sizeof(struct sockaddr_in)) < 0) {
        errorFunction("Eroare la functia bind (portul e probabil ocupat)");
    }

    // Trecerea in modul de ascultare
    if (listen(*server_socket, BACKLOG_LENGTH) < 0) {// Nu e blocanta
        errorFunction("Eroare la functia listen");
    }
}


void server_activity(int server_socket, struct sockaddr_in server_address ) {
    int arr_of_sockets[2], players = 0;

    while (1) {
        socklen_t size = sizeof(server_address);
        //functia asta e blocanta si preia clientii din acea coada de asteptare
        //returneaza un descriptor de socket diferit pentru fiecare client conectat
        int socket_for_client = accept(server_socket, (struct sockaddr *)&server_address, &size);
        if (socket_for_client < 0) {
            errorFunction("Extragerea a esuat. Conexiunea a fost intrerupta(accept esuat)");
        }

        Packet p;
        memset(&p, 0 , sizeof(Packet));
        p.status = STATUS_ON_GOING;
        p.type = WAIT_FOR_OPPONENT;
        if (players == 1 && (send(socket_for_client, &p, sizeof(Packet), 0) < 0)) {
            printf("Nu s-a transmis mesajul de asteptare dupa oponent\n");
        }
        printf("S-a conectat un client nou de la adresa IP %s.\n", inet_ntoa(server_address.sin_addr));


        arr_of_sockets[players++] = socket_for_client;
        if (players == 2) {
            //dam drumul la un nou joc
            int *v = malloc(2 * sizeof(int));
            if (!v) {
                errorFunction("Eroare la malloc pentru alocarea descriptorilor de jucatori\n");
            }
            v[0] = arr_of_sockets[0];
            v[1] = arr_of_sockets[1];
            pthread_t tid;
            pthread_create(&tid, NULL, game, v);//nu pot trimite arr_socket pentru ca e memorie partajata cu threadul principal, trebuie creat alt tablou separat pt fiecare thread
            pthread_detach(tid);
            players = 0;
        }
    }
}

void *game(void *player_socket) {//desfasurarrea fiecarui meci
    int *player = (int *)player_socket;

    Packet pachet;
    memset(&pachet, 0 , sizeof(Packet));

    ssize_t bytes_recv = recv(player[0], &pachet, sizeof(Packet), 0);//primul conectat care poate fi ori X ori O
    if (bytes_recv == 0) {
        printf("Player disconnected!\n");
        pachet.status = STATUS_OPPONENT_DISCONECTED;
        pachet.type = END_GAME;
        send(player[1], &pachet, sizeof(Packet), 0);
        //oprim meciul
        free_memory(player, player[0], player[1]);
        return NULL;
    }

    bytes_recv = recv(player[1], &pachet, sizeof(Packet), 0);
    if (bytes_recv == 0) {
        printf("Player disconnected!\n");
        pachet.status = STATUS_OPPONENT_DISCONECTED;
        pachet.type = END_GAME;
        send(player[0], &pachet, sizeof(Packet), 0);
        //oprim meciul
        free_memory(player, player[0], player[1]);
        return NULL;
    }//am primit pachetul de conectare si a juactorului 2


    while (1) {
        //ciclul de viata al unui singur meci o singura data
        //ce face fiecare thread
        //stim ca vom primi doar cate 2 jucatori, deci lungimea tabloului e de 2 elemente
        //alegem random cine e X si cine e O
        int ind_X, ind_O;
        ind_X = random_nr();
        ind_O = (ind_X + 1) % 2;
        //player[0] e descriptorul pentru primul socket de jucator si celalalt pentru al doilea

        /*
        //trimitem pachetul de asteptare primului jucator ca sa astepte dupa al doilea
        pachet.status = STATUS_ON_GOING;
        pachet.type = WAIT_FOR_OPPONENT;
        send(player[0], &pachet, sizeof(Packet), 0); */

        //trimitem simbolul jucatorului X
        pachet.symbol = 'X';
        pachet.type = START_GAME;
        send(player[ind_X], &pachet, sizeof(Packet), 0);

        //trimitem simbolul jucatorului O
        pachet.symbol = 'O';
        pachet.type = START_GAME;
        send(player[ind_O], &pachet, sizeof(Packet), 0);


        //am trimis amandurora ce simbol au si amandoi sunt in start game, acum X incepe si O asteapta
        //tabla goala inca nu e afisata la niciun client
        init_table(pachet.table);//facem tabla in memorie
        pachet.type = UPDATE_TABLE;
        send(player[ind_X], &pachet, sizeof(Packet), 0);
        send(player[ind_O], &pachet, sizeof(Packet), 0);
        //acum ambii clienti au tabla goala pe ecran

        for (int i = 0; i < 9; i++) {
            if (i%2 == 0) {
                //muta X
                if (choose_move(player[ind_X], player[ind_O], 'X', &pachet) == -1) {//cine trebuia sa aleaga s-a deconectat
                    //oprim meciul
                    free_memory(player, player[0], player[1]);
                    return NULL;
                }
            }
            else {
                //muta O
                if (choose_move(player[ind_O], player[ind_X], 'O', &pachet) == -1) {//cine trebuia sa aleaga s-a deconectat
                    //oprim meciul
                    free_memory(player, player[0], player[1]);
                    return NULL;
                }
            }
            //la finalul fiecarei mutari valide verificam starea jocului
            int game_state = game_over(pachet.table);
            switch (game_state) {
                case 0://inca se joaca
                    //nu trebuie facut nimic, continuam normal
                    break;
                case 1://remiza
                    i = 10;//oprim forul
                    pachet.status = STATUS_EVEN;
                    pachet.type = END_GAME;
                    send(player[ind_X], &pachet, sizeof(Packet), 0);
                    send(player[ind_O], &pachet, sizeof(Packet), 0);
                    break;
                case 2://castiga X
                    i = 10;
                    pachet.status = STATUS_WIN;
                    pachet.type = END_GAME;
                    send(player[ind_X], &pachet, sizeof(Packet), 0);

                    pachet.status = STATUS_LOOSE;
                    send(player[ind_O], &pachet, sizeof(Packet), 0);
                    break;
                case 3://castiga O
                    i = 10;
                    pachet.status = STATUS_WIN;
                    pachet.type = END_GAME;
                    send(player[ind_O], &pachet, sizeof(Packet), 0);

                    pachet.status = STATUS_LOOSE;
                    send(player[ind_X], &pachet, sizeof(Packet), 0);
                    break;
            }
        }
    }
    free_memory(player, player[0], player[1]);
    return NULL;
}