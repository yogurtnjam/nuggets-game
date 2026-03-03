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

int main(int argc, char* argv[]) {
    // just parse args and exit for now
}

typedef struct {
    grid_t*   grid;                      // the loaded game grid
    player_t* players[MaxPlayers];       // array of player pointers, indexed by letter offset
    int       numPlayers;                // total number of players who have ever joined
    addr_t    spectator;                 // network address of the current spectator
    bool      hasSpectator;             // true if a spectator is currently connected
    int       goldRemaining;             // total gold nuggets not yet collected
    int       goldPiles[GoldMaxNumPiles];// nugget count per pile
    int       numPiles;                  // number of gold piles placed at game start
} game_t;

static game_t game;                      // the one global variable in server.c
