#include <ncurses.h>
#include "grafica.h"
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <netinet/in.h>

void start_visual_interface() {
    initscr();//initializeaza ecranul si  trece terminalul in modul grafic si aloca memorie pentru ecranul principal(stdscr)
    cbreak();//dezactiveaza trimiterea caracterelor scrise doar la enter => cum tastezi cum se trimite
    noecho();//dezactiveaza afisarea caracterelor tastate in terminal
    keypad(stdscr, TRUE);//activeaza tastele non-caracter(cum ar fi sagetile stanga-dreapta-sus-jos)  FALSE le dezactiveaza  ,  toate astea pe fereastra stdscr
    curs_set(0);//0 ascunde cursorul care palpaie in terminal, 1= cursore normal, 2 = cursor foarte vizibil
    clear();//curata terminalul ca sa rama gol
}

void stop_visual_interface() {
    clear();
    mvprintw(10, 10, "Closing the app ...");
    refresh();
    sleep(2);
    endwin();
}

void wait_connecting_message() {
    mvprintw(1,10,"->Wait for your opponent to log in...\n");
    refresh();//fara refresh nu se afiseaza pe terminal
    sleep(3);
}

void game_init(char sym) {
    clear();
    mvprintw(1,10,"->You are %c! Good luck!\n", sym);
    refresh();
    sleep(3);
}

void status_message(const char *msg) {
    move(1,10);
    clrtoeol();//sterge doar linia la care sunt
    printw("%s\n", msg);
    refresh();
    //fara sleep ca altfel apare delay
}

void draw_table(char t[3][3]) {
    int start_y = 5;  // Linia de start pe ecran
    int start_x = 10; // Coloana de start pe ecran

    for (int rand = 0; rand < 3; rand++) {
        move(start_y + rand * 2, start_x);

        // Afisam valorile (daca e caracter nul din memset, punem spatiu gol)
        char caracter[3];
        for (int i = 0 ; i < 3 ; i++)
            caracter[i] = (t[rand][i] == 'X' || t[rand][i] == 'O') ? t[rand][i] : ' ';

        printw(" %c | %c | %c ", caracter[0], caracter[1], caracter[2]);

        // Desenam linia orizontala despartitoare doar intre randuri
        if (rand < 2) {
            move(start_y + rand * 2 + 1, start_x);
            printw("---|---|---");
        }
    }
    refresh();
    /*
     Tabla va arata asa:

      ! | ! | !
     ---|---|---
      ! | ! | !
     ---|---|---
      ! | ! | !
     */
}


void get_player_move(int *line, int *col) {
    int line_curr = 0, col_curr = 0;
    curs_set(1);//facem vizibil cursorul
    while (1) {
        //la linie inmultim cu 2 pentru ca o linie din matrice e reprezentata de 2 linii de terminal(cu sseparatorul de linii ---|---|---)
        //la coloana inmultim cu 4 pentru ca

        move(5 + line_curr * 2, 11 + col_curr * 4);//mutam cursorul unde suntem in matrice fizic pe ecran(matricea incepe de la linia 5 col 10)
        refresh();
        int tasta = getch();
        int exit = 0;
        switch (tasta) {
            case KEY_UP:
                if (line_curr > 0)
                    line_curr--;
                break;
            case KEY_DOWN:
                if (line_curr < 2)
                    line_curr++;
                break;
            case KEY_RIGHT:
                if (col_curr < 2)
                    col_curr++;
                break;
            case KEY_LEFT:
                if (col_curr > 0)
                    col_curr--;
                break;
            case '\n':
                *line = line_curr;
                *col = col_curr;
                curs_set(0);
                exit = 1;
                break;
            default:
                status_message("Use just direction arrows!");
        }
        if (exit)
            break;
    }

}

int end_game_handler(GameStatus match) {
    clear(); // Curățăm tabla de joc pentru a afișa clar rezultatul
    switch (match) {
        case STATUS_ON_GOING:
            break;
        case STATUS_EVEN:
            mvprintw(10, 10, "Even game!");
            break;
        case STATUS_LOOSE:
            mvprintw(10, 10, "You loose!");
            break;
        case STATUS_WIN:
            mvprintw(10, 10, "You won!");
            break;
        case STATUS_OPPONENT_DISCONECTED:
            mvprintw(10, 10, "Opponent has disconnected!");
            refresh();
            sleep(2);
            return 0;
            break;
    }

    mvprintw(12, 10, "Press ENTER to play again or 'Q' to quit.");
    refresh();

    //așteptăm decizia clară a jucătorului
    while (1) {
        int ch = getch();
        if (ch == 'q' || ch == 'Q') {
            return 0; // Vrea să iasă
        } else if (ch == '\n') {
            clear();
            mvprintw(10, 10, "Waiting for server to start a new match...");
            refresh();
            return 1; // Vrea să continue
        }
    }
}
