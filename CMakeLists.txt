cmake_minimum_required(VERSION 3.20)
project(X_si_0 C)

set(CMAKE_C_STANDARD 99)

# Configurare Pthreads (necesar pentru server)
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# Configurare Ncurses (necesar pentru client)
find_package(Curses REQUIRED)
include_directories(${CURSES_INCLUDE_DIR})

# Vizibilitate pentru directorul common
include_directories(common)

# ----------------- TARGET SERVER -----------------
add_executable(server
        server/server.c
        server/game.c
        server/game.h
        common/comun.h
)
target_link_libraries(server Threads::Threads)

# ----------------- TARGET CLIENT -----------------
add_executable(client
        client/client.c
        client/grafica.c
        client/grafica.h
        common/comun.h
)
target_link_libraries(client ${CURSES_LIBRARIES})