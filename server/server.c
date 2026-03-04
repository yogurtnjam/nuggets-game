/*
 * server.c — CS 50 Nugget Game 
 *
 * The server is a program that implements all game logic. 
 * It reads a map file at startup, receives UDP messages 
 * from clients (PLAY, SPECTATE, KEY). As the output, the 
 * server sends OK, GRID, GOLD, DISPLAY, QUIT, and ERROR 
 * messages to clients over UDP. When the game ends it prints
 * a game-over summary table to stdout. All other diagnostic 
 * information is logged to stderr. 
 * 
 * The server is run as: ./server map.txt [seed]
 *
 * Team 2, CS 50 26W
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../player/player.h"
#include "../grid/grid.h"

/**************** function prototypes ****************/
// Youmi:
static bool parseArgs(int argc, char* argv[], char** mapfile, int* seed);
static void initializeGold(void);
static bool handleMessage(void* arg, const addr_t from, const char* message);
static void handlePlay(const addr_t from, const char* name);
static void handleSpectate(const addr_t from);
static void handleKey(const addr_t from, char key);
// Max: 
static bool doMove(player_t* player, int dr, int dc);
static void updateAllClients(void);
static void gameOver(void);
static player_t* findPlayer(const addr_t from);
static void sanitizeName(char* name);


int main(int argc, char* argv[]) {
    /* call parseArgs(); exit non-zero on failure
        if seed provided
            call srand(seed)
        else
            call srand(getpid())
        call grid_load(mapfile); exit non-zero if NULL returned
        initialize game struct: numPlayers=0, goldRemaining=GoldTotal, hasSpectator=false
        call initializeGold()
        initialize message module and announce port number
        enter message_loop(stdin=false, handleMessage)
        grid_delete(game.grid)
        for each player in game.players: free name, knownMap, player struct
        exit 0
        */
}





