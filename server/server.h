#ifndef SERVER_H
#define SERVER_H

#include <stdbool.h>

/**************** game_t struct ****************/
static game_t game;

/**************** initializeGold ****************/
/* distributes gold piles randomly across the map at startup */
static void initializeGold(void);

/**************** handleMessage ****************/
/* dispatches each incomin client message to the appropriate handler */
static bool handleMessage(void* arg, const addr_t from, const char* message);

/**************** handlePlay ****************/
/* admits a new player and sends initial game state */
static void handlePlay(const addr_t from, const char* name);

/**************** handleSpectate ****************/
/* admits a new player and sends initial game state */
static void handleSpectate(const addr_t from);

/**************** handleKey ****************/
/* processes a player or spectator keystroke */
static void handleKey(const addr_t from, char key);

/**************** doMove ****************/
/* attempts one step of player movement */
static bool doMove(player_t* player, int dr, int dc);

/**************** updateAllClients ****************/
/* sends a fresh display to every connected client */
static void updateAllClients(void);

/**************** gameOver ****************/
/* broadcasts the final summary and exits */
static void gameOver(void);


