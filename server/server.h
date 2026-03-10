/*
 * server.h - header file for the Nuggets game server
 *
 * Defines constants, data structures, and function prototypes
 * used by server.c. Other modules (e.g. grid) should not need
 * to include this file directly.
 *
 * Team 2, CS50, Winter 2026
 */

#ifndef SERVER_H
#define SERVER_H

#include <stdbool.h>
#include "support/message.h"
#include "grid.h"

/**************** constants ****************/
static const int MaxNameLength   = 50;   // max characters in a player name
static const int MaxPlayers      = 26;   // maximum number of players
static const int GoldTotal       = 250;  // total gold nuggets in the game
static const int GoldMinNumPiles = 10;   // minimum number of gold piles
static const int GoldMaxNumPiles = 30;   // maximum number of gold piles

/**************** data structures ****************/

/*
 * player_t - represents one connected player
 */
typedef struct {
    char   letter;      // assigned letter 'A'..'Z'
    char*  name;        // sanitized real name, truncated to MaxNameLength
    addr_t addr;        // network address of this player's client
    int    row;         // current row position in the grid
    int    col;         // current column position in the grid
    int    purse;       // number of gold nuggets collected
    bool   active;      // false once the player has quit
    char*  knownMap;    // string recording all gridpoints this player has ever seen
} player_t;

/*
 * game_t - all server-side game state in one struct
 *
 * Declared here for reference; the actual instance (static game_t game)
 * lives in server.c and is not exposed externally.
 */
typedef struct {
    grid_t*   grid;                        // the loaded game grid
    player_t* players[26];                 // array of player pointers, indexed by letter offset
    int       numPlayers;                  // total players who have joined so far
    addr_t    spectator;                   // network address of current spectator
    bool      hasSpectator;               // true if a spectator is currently connected
    int       goldRemaining;               // gold nuggets not yet collected
    int       goldPiles[30];              // nugget count for each pile placed at game start
    int       numPiles;                    // number of gold piles placed at game start
} game_t;

#endif // SERVER_H