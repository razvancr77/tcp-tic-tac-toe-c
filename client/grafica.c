//
// Created by rzv on 10/19/26.
//

#include "grafica.h"
#include "comun.h"


void start_visual_interface() {
    initscr();//initializeaza ecranul si  trece terminalul in modul grafic si aloca memorie pentru ecranul principal(stdscr)
    cbreak();//dezactiveaza trimiterea caracterelor scrise doar la enter => cum tastezi cum se trimite
    noecho();//dezactiveaza afisarea caracterelor tastate in terminal
    keypad(stdscr, TRUE);//activeaza tastele non-caracter(cum ar fi sagetile stanga-dreapta-sus-jos)  FALSE le dezactiveaza  ,  toate astea pe fereastra stdscr
    curs_set(0);//0 ascunde cursorul care palpaie in terminal, 1= cursore normal, 2 = cursor foarte vizibil
    clear();//curata terminalul ca sa rama gol
}

void stop_visual_interface(){endwin();}

void wait_message() {
    mvprintw(10,10,"Wait for your opponent to log in...\n");
    refresh();//fara refresh nu se afiseaza pe terminal
}

void game_init(char sym) {
    clear();
    mvprintw(10,10,"You are %c! Good luck!\n", sym);
    refresh();
}