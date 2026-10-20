#include <stdio.h>
#include "comun.h"
#include <sys/socket.h>  // Structuri și funcții de bază: socket(), bind(), listen(), accept(), connect()
#include <netinet/in.h>  // Structuri pentru protocoale de internet (ex: struct sockaddr_in pentru port și IP)
#include <arpa/inet.h>   // Funcții de conversie pentru adrese IP (ex: inet_pton(), htons())
#include <unistd.h>      // Funcții POSIX standard pentru I/O de sistem: close(), read(), write()
#include <stdlib.h>      // Pentru controlul execuției programului (exit, EXIT_FAILURE)
#include <sys/types.h>

void errorFunction(const char *message) {
    fprintf(stderr, "%s\n", message);
    exit(1);
}

int main() {
    int socket_descriptor_client = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_descriptor_client < 0) {
        errorFunction("Functia socket() a esuat la client");
    }


    return 0;
}