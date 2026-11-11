#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include "comun.h"
#include "game.h"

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


void *game(void *player_socket) {//desfasurarrea fiecarui meci
    int *player = (int *)player_socket;

    Packet pachet;
    memset(&pachet, 0 , sizeof(Packet));
    char name1[NAME_LENGTH], name2[NAME_LENGTH];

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
    strcpy(name1, pachet.name);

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
    strcpy(name2, pachet.name);

    int ong = 1;
    while (ong) {
        printf("Game started : %s VS %s\n", name1, name2);
        //ciclul de viata al unui singur meci o singura data
        //ce face fiecare thread
        //stim ca vom primi doar cate 2 jucatori, deci lungimea tabloului e de 2 elemente
        //alegem random cine e X si cine e O
        int ind_X, ind_O;
        ind_X = random_nr();
        ind_O = (ind_X + 1) % 2;
        //player[0] e descriptorul pentru primul socket de jucator si celalalt pentru al doile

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
        //e gata meciul si vedem daca se continua cu reluarea meciului sau incheierea acestuia
        //asteptam pachetele de la ambii jucatori
        bytes_recv = recv(player[0], &pachet, sizeof(Packet), 0);
        if (bytes_recv == 0) {
            printf("Player disconnected!\n");
            pachet.status = STATUS_OPPONENT_DISCONECTED;
            pachet.type = END_GAME;
            send(player[1], &pachet, sizeof(Packet), 0);
            //oprim meciul
            free_memory(player, player[0], player[1]);
            return NULL;
        }

        //am primit primul pachet cu decizia primului jucator
        if (pachet.status == STATUS_OPPONENT_DISCONECTED) {//jucatorul 0 vrea sa iasa
            ong = 0;
            //il anuntam si pe celalalt
            pachet.type = END_GAME;
            pachet.status = STATUS_OPPONENT_DISCONECTED;
            send(player[1], &pachet, sizeof(Packet), 0);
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
        }

        if (pachet.status == STATUS_OPPONENT_DISCONECTED) {//jucatorul 1 vrea sa iasa
            ong = 0;
            //il anuntam si pe celalalt
            pachet.type = END_GAME;
            pachet.status = STATUS_OPPONENT_DISCONECTED;
            send(player[0], &pachet, sizeof(Packet), 0);
        }
    }
    free_memory(player, player[0], player[1]);
    return NULL;
}



void server_activity(int server_socket, struct sockaddr_in server_address ) {
    int arr_of_sockets[2], players = 0;

    while (1) {
        socklen_t size = sizeof(server_address);
        //'accept' e blocanta si preia clientii din acea coada de asteptare
        //returneaza un descriptor de socket diferit pentru fiecare client conectat
        int socket_for_client = accept(server_socket, (struct sockaddr *)&server_address, &size);
        if (socket_for_client < 0) {
            errorFunction("Extragerea a esuat. Conexiunea a fost intrerupta(accept esuat)");
        }

        arr_of_sockets[players++] = socket_for_client;
        Packet p;
        memset(&p, 0 , sizeof(Packet));
        p.status = STATUS_ON_GOING;
        p.type = WAIT_FOR_OPPONENT;
        if (players == 1 && (send(socket_for_client, &p, sizeof(Packet), 0) < 0)) {//
            printf("Nu s-a transmis mesajul de asteptare dupa oponent\n");
        }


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





int main() {
    srand(time(NULL));//pentru generare random

    //Crearea socket-ului
    int server_socket;
    struct sockaddr_in server_address;
    setup_server_network(&server_socket, &server_address);
    //de aici in continuare sistemul de operare sta si asculta neincetat conectarea clientilor

    server_activity(server_socket, server_address);
    //serverul se opreste din terminal cu CTRL + C  (SO curata singur server_socket)
    close(server_socket);
    return 0;
}