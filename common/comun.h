//
// Created by rzv on 10/19/26.
//

#ifndef X_SI_0_COMUN_H
#define X_SI_0_COMUN_H

#define PORT_SERVER 8080
#define NAME_LENGTH 50

typedef enum {
    CONECTING,       // Client -> Server: Trimite numele jucătorului
    WAIT_FOR_OPPONENT,        // Server -> Client: Așteaptă un partener
    START_GAME,       // Server -> Client: Meci început, se asignează X sau O
    UPDATE_TABLE,    // Server -> Client: Trimite starea curentă a matricei
    YOUR_ROUND,        // Server -> Client: Cere input (linie, coloană) de la client
    OPPONENT_TURN,  // Server -> Client: Blochează input-ul clientului, așteaptă mutarea celuilalt
    CLIENT_MOVE,   // Client -> Server: Trimite coordonatele alese
    INVALID_MOVE, // Server -> Client: Coordonate greșite/ocupate, repetă runda
    END_GAME        // Server -> Client: Joc terminat (câștig, pierdere, remiză, deconectare adversar)
} MessageType;

typedef enum {
    STATUS_ON_GOING,
    STATUS_WIN,
    STATUS_LOOSE,
    STATUS_EVEN,
    STATUS_OPPONENT_DISCONECTED
} GameStatus;

typedef struct {
    MessageType type;                                   // Ce acțiune dictează pachetul
    char name[NAME_LENGTH];                        // Folosit la CONECTING
    char symbol;                                    // 'X' sau 'O'
    int line;                                      // Mutarea jucătorului (0-2)
    int col;                                    // Mutarea jucătorului (0-2)
    char table[3][3];               // Matricea sincronizată de server
    GameStatus status;                               // Valid doar dacă type == END_GAME
    char info_text[128];                            // Mesaj text opțional pentru afișare în UI
} Packet;
#endif //X_SI_0_COMUN_H