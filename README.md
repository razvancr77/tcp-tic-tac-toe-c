# Multiplayer Tic-Tac-Toe (Client–Server in C)

A networked, multi-session Tic-Tac-Toe (X & O) game implemented in C for Linux/POSIX systems. The application follows a strict Client–Server architecture using TCP sockets, POSIX threads (pthreads) for concurrent game sessions, and an interactive terminal user interface built with ncurses.

## Architecture & Design

The system is decoupled into three main modules:

* Server (server/): Acts as the single source of truth. It listens for incoming TCP connections, pairs clients into matches, assigns symbols (X / O) randomly, validates moves, evaluates win/draw/disconnect conditions, and spawns a detached POSIX thread (pthread_create + pthread_detach) per match so multiple games can run simultaneously.
* Client (client/): A lightweight terminal UI client with zero game-rule logic. It connects to the server, sends player input, and renders board updates and status prompts using ncurses.
* Shared Protocol (common/comun.h): Defines the binary Packet structure, MessageType state-machine events (CONECTING, WAIT_FOR_OPPONENT, START_GAME, UPDATE_TABLE, YOUR_ROUND, OPPONENT_TURN, CLIENT_MOVE, INVALID_MOVE, END_GAME), and GameStatus outcomes exchanged over TCP.

## Features

* Concurrent Matchmaking: Supports multiple simultaneous 2-player matches via multithreading.
* Strict Server-Side Validation: Prevents out-of-bounds moves, overwriting occupied cells, or client-side tampering.
* Interactive Terminal UI (ncurses): Navigate the 3x3 grid smoothly using the arrow keys (Up, Down, Left, Right) and confirm moves with Enter.
* Graceful Disconnect & Replay Handling: Detects abrupt client disconnections mid-game, notifies the remaining player, and supports starting a rematch (Enter) or exiting (Q) at the end of a round.

## Project Structure

* CMakeLists.txt — CMake build configuration (targets: server, client)
* common/comun.h — Shared TCP packet protocol, enums, and constants
* server/server.c — Socket setup, client pairing, and thread spawning
* server/game.h — Game logic declarations
* server/game.c — Move validation, board state, and win/draw checks
* client/client.c — TCP client loop and protocol state dispatcher
* client/grafica.h — Terminal UI function declarations
* client/grafica.c — ncurses rendering and keyboard input handling

## Prerequisites

* OS: Linux / POSIX-compliant environment
* Compiler & Build Tools: gcc (C99 standard), cmake (version 3.20+)
* Libraries: pthread (POSIX Threads) and ncurses (libncurses-dev)
* Debian/Ubuntu install command: sudo apt update && sudo apt install build-essential cmake libncurses-dev

## Build & Run

1. Create a build folder and compile with CMake: mkdir -p build && cd build && cmake .. && make
2. Start the server in Terminal 1: ./server
3. Start Player 1 in Terminal 2: ./client
4. Start Player 2 in Terminal 3: ./client
5. Enter a player name when prompted in each client terminal. Once both players connect, the match begins automatically.

## Controls

* Arrow Keys (Up, Down, Left, Right): Move cursor across the 3x3 board
* Enter: Confirm move / Start rematch after game over
* Q: Quit after game over
