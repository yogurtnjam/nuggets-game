#ifndef CLIENT_H
#define CLIENT_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "../support/message.h"

/**************** global types ****************/
typedef struct client_state {
    bool isPlayer;          // true if player, false if spectator
    char playerID;          // player's letter ID assigned by server
    int gold_collected;     // gold in purse
    int gold_remaining;     // gold left in game
    int gold_justFound;     // gold found in last move
    int nrows;              // grid rows
    int ncols;              // grid cols
    addr_t serverAddr;      // server address
    char* playerName;       // player's real name
} client_state_t;

/**************** functions ****************/

/**************** main ****************/
/* Parse arguments, initialize ncurses, connect to server */
int main(const int argc, char* argv[]);

/**************** initDisplay ****************/
/* Initialize ncurses display */
void initDisplay(void);

/**************** handleInput ****************/
/* Handle keyboard input from user, send KEY message to server */
/* Returns false if game should quit */
bool handleInput(void* arg);

/**************** handleMessage ****************/
/* Handle incoming messages from server */
/* Returns false if game should quit */
bool handleMessage(void* arg, const addr_t from, const char* message);

/**************** parseOK ****************/
/* Handle OK message from server - stores player ID */
void parseOK(const char* message);

/**************** parseGRID ****************/
/* Handle GRID message - initialize ncurses window */
void parseGRID(const char* message);

/**************** parseGOLD ****************/
/* Handle GOLD message - update gold counts */
void parseGOLD(const char* message);

/**************** parseDISPLAY ****************/
/* Handle DISPLAY message - update the map on screen */
void parseDISPLAY(const char* message);

/**************** parseQUIT ****************/
/* Handle QUIT message - clean up and exit */
void parseQUIT(const char* message);

/**************** parseERROR ****************/
/* Handle ERROR message - display error to user */
void parseERROR(const char* message);

/**************** updateStatusLine ****************/
/* Update the top status line with gold info */
void updateStatusLine(void);

/**************** cleanupDisplay ****************/
/* Clean up ncurses before exit */
void cleanupDisplay(void);

#endif // CLIENT_H