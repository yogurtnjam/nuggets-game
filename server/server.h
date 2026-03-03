#ifndef SERVER_H
#define SERVER_H

#include <stdbool.h>

/**************** game_t struct ****************/
static game_t game;

/**************** initializeGold ****************/
static void initializeGold(void);

/**************** handleMessage ****************/
static bool handleMessage(void* arg, const addr_t from, const char* message);

/**************** handlePlay ****************/
static void handlePlay(const addr_t from, const char* name);

/**************** handleSpectate ****************/
static void handleSpectate(const addr_t from);

/**************** handleKey ****************/
static void handleKey(const addr_t from, char key);

/**************** doMove ****************/
static bool doMove(player_t* player, int dr, int dc);

/**************** updateAllClients ****************/
static void updateAllClients(void);

/**************** gameOver ****************/
static void gameOver(void);

/**************** findPlayer ****************/
static player_t* findPlayer(const addr_t from);

/**************** sanitizeName ****************/
static void sanitizeName(char* name);
