#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "comun.h"


#define BACKLOG_LENGTH 10//cati uitilizatori ii poate tine in coada de asteptare serverul fara sa dea eroare
void errorFunction(const char *message) {
    perror(message);
    exit(1);
}



void *game(void *player_socket) {
    //ce face fiecare thread
    //stim ca vom primi doar cate 2 jucatori, deci lungimea tabloului e de 2 elemente
    return NULL;
}


int main() {
    //Crearea socket-ului
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);//TCP
    if (server_socket < 0) {
        errorFunction("Eroare la crearea socket-ului de server");
    }

    // Prevenirea erorii "Address already in use" la reporniri rapide
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        errorFunction("Eroare la setarea optiunilor socket-ului");
    }

    // Pregatirea adresei si portului
    struct sockaddr_in server_address;
    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = INADDR_ANY; // Asculta pe orice adresa IP a masinii
    server_address.sin_port = htons(PORT_SERVER); // Setat la 8080 in comun.h

    //Legarea socket-ului (Bind)
    if (bind(server_socket, (struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
        errorFunction("Eroare la functia bind (portul e probabil ocupat)");
    }

    // Trecerea in modul de ascultare
    if (listen(server_socket, BACKLOG_LENGTH) < 0) {// Nu e blocanta
        errorFunction("Eroare la functia listen");
    }
    //de aici in continuare sistemul de operare sta si asculta neincetat conectarea clientilor

    int arr_of_sockets[2], players = 0;

    int running = 1;
    while (running) {
        socklen_t size = sizeof(server_address);
        //functia asta e blocanta si preia clientii din acea coada de asteptare
        //returneaza un descriptor de socket diferit pentru fiecare client conectat
        int socket_for_client = accept(server_socket, (struct sockaddr *)&server_address, &size);
        if (socket_for_client < 0) {
            errorFunction("Extragerea a esuat. Conexiunea a fost intrerupta(accept esuat)");
        }

        printf("S-a conectat un client nou de la adresa IP %s.\n", inet_ntoa(server_address.sin_addr));

        arr_of_sockets[players++] = socket_for_client;
        if (players == 2) {
            //dam drumul la un nou joc
            pthread_t tid;
            pthread_create(&tid, NULL, game, );//nu pot trimite arr_socket pentru ca e memorie partajata cu threadul principal, trebuie creat alt tablou separat pt fiecare thread

            players = 0;
        }
    }
    close(server_socket);
    return 0;
}