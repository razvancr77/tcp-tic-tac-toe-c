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
    if (listen(server_socket, BACKLOG_LENGTH) < 0) {
        errorFunction("Eroare la functia listen");
    }

    //printf("Serverul a pornit si asculta conexiuni pe portul %d...\n", PORT_SERVER);



    close(server_socket);
    return 0;
}