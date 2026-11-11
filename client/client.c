#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include "comun.h"
#include <sys/socket.h>  // Structuri și funcții de bază: socket(), bind(), listen(), accept(), connect()
#include <netinet/in.h>  // Structuri pentru protocoale de internet (ex: struct sockaddr_in pentru port și IP)
#include <arpa/inet.h>   // Funcții de conversie pentru adrese IP (ex: inet_pton(), htons())
#include <unistd.h>      // Funcții POSIX standard pentru I/O de sistem: close(), read(), write()
#include <stdlib.h>      // Pentru controlul execuției programului (exit, EXIT_FAILURE)
#include <sys/types.h>
#include "grafica.h"


//functiile din main
void errorFunction(const char *message) {
    fprintf(stderr, "%s\n", message);
    exit(1);
}

void network_setup(int *socket_descriptor_client, struct sockaddr_in *server_address) {
    //crearea socketului pentru IPv4 TCP
    *socket_descriptor_client = socket(AF_INET, SOCK_STREAM, 0);
    if (*socket_descriptor_client < 0) {
        errorFunction("Functia socket() a esuat la client");
    }

    //conectarea
    // Pregatirea adresei serverului
    server_address->sin_family = AF_INET;// Setam familia pentru IPv4
    // Setam portul (folosim htons pentru a converti formatul local in format de retea -> little endian in big endian)
    server_address->sin_port = htons(PORT_SERVER);
    // Convertim IP-ul de loopback "127.0.0.1" in format binar
    if (inet_pton(AF_INET, "127.0.0.1", &server_address->sin_addr) <= 0) {
        errorFunction("Eroare la conversia adresei IP");
    }
}


void connect_to_server(int socket_descriptor_client, struct sockaddr_in server_address) {
    int cnt = connect(socket_descriptor_client, (struct sockaddr *)&server_address, sizeof(server_address));
    if (cnt < 0) {
        close(socket_descriptor_client);
        errorFunction("Functia connect() a esuat la client");
    }
}

void send_coneccting_packet(Packet *packet, int socket_descriptor_client) {
    memset(packet, 0, sizeof(Packet));
    packet->type = CONECTING;
    printf("Your name : ");
    if ( fgets(packet->name, NAME_LENGTH - 1, stdin) )
    {
        if (packet->name[strlen(packet->name) - 1] == '\n') {
            packet->name[strlen(packet->name) - 1] = '\0';
        }
    }else {
        close(socket_descriptor_client);
        errorFunction("Nu s-a putu citi numele jucatorului");
    }

    if (send(socket_descriptor_client, &packet, sizeof(Packet), 0) < 0) {
        close(socket_descriptor_client);
        errorFunction("Eroare la trimiterea pachetului CONECTING");
    }
}

void play_using_server(Packet *packet, int socket_descriptor_client) {
    int interface_on = 0;//ca sa nu initializam ecranul demai multe ori(flag)
    int running = 1;
    char symbol = '\0';
    while (running) {
        //citim ce ne transmite serverul, recv fiind blocanta
        int bytes_received = recv(socket_descriptor_client, packet, sizeof(Packet), 0);
        if(bytes_received == 0) {
            fprintf(stderr, "Serverul a inchis conexiunea.\n");
            break;
        }
        else if (bytes_received < 0) {
            close(socket_descriptor_client);
            errorFunction("Eroare de retea");
        }
        //am citit deja si in continuare vedem ce ne-a trimis
        switch (packet->type) {
            case WAIT_FOR_OPPONENT:
                if (!interface_on) {
                    start_visual_interface();
                    interface_on = 1;
                }
                wait_connecting_message();
                break;
            case START_GAME:
                if (!interface_on) {
                    start_visual_interface();
                    interface_on = 1;
                }
                symbol = packet->symbol;
                game_init(packet->symbol);
                break;
            case UPDATE_TABLE:
                draw_table(packet->table);
                break;
            case YOUR_ROUND:
                char mesaj[1024];
                sprintf(mesaj, "->Your turn. Make a choice using UP/DOWN/RIGHT/LEFT arrows. Send position by pressing ENTER. (You are %c)", symbol);
                status_message(mesaj);
                get_player_move(&packet->line, &packet->col);
                packet->type = CLIENT_MOVE;
                if (send(socket_descriptor_client, packet, sizeof(Packet), 0) < 0) {
                    close(socket_descriptor_client);
                    errorFunction("Eroare la trimiterea pachetului CLIENT_MOVE");
                }
                break;
            case OPPONENT_TURN:
                status_message("->Opponent turn. Please wait!");
                break;
            case INVALID_MOVE:
                status_message("->INVALID MOVE! Try again.");
                break;
            case END_GAME:
                running = end_game_handler(packet->status);
                packet->status = STATUS_OPPONENT_DISCONECTED;
                if (running) {
                    packet->status = STATUS_ON_GOING;
                }
                send(socket_descriptor_client, packet, sizeof(Packet), 0);
                break;
            case CONECTING:
                //nimic
                break;
            case CLIENT_MOVE:
                //nimic
                break;
        }
    }
}


int main() {
    int socket_descriptor_client;
    struct sockaddr_in server_address;
    network_setup(&socket_descriptor_client, &server_address);

    connect_to_server(socket_descriptor_client, server_address);
    //in acest punct clientul e conectat la server

    Packet packet;
    send_coneccting_packet(&packet, socket_descriptor_client);
    //am trimis datele de conectare
    //acum intram in asteptare si jucam jocul comunicand cu serverul
    play_using_server(&packet, socket_descriptor_client);
    //e gata jocul
    stop_visual_interface();
    close(socket_descriptor_client);
    return 0;
}