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