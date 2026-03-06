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
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include "../support/message.h"
#include "../support/log.h"
#include "../grid/grid.h"


/**************** constants ****************/
static const int MaxNameLength   = 50;
static const int MaxPlayers      = 26;
static const int GoldTotal       = 250;
static const int GoldMinNumPiles = 10;
static const int GoldMaxNumPiles = 30;

/**************** map character constants ****************/
static const char roomSpot    = '.';
static const char passageSpot = '#';
static const char goldPile    = '*';

/**************** data structures ****************/

/* Represents one connected player */
typedef struct {
    char   letter;                // assigned letter 'A'..'Z'
    char*  name;                  // sanitized real name
    addr_t addr;                  // network address
    int    row;                   // current row in grid
    int    col;                   // current column in grid
    int    purse;                 // gold nuggets collected
    bool   active;                // false if player has quit
    char*  knownMap;              // all gridpoints this player has ever seen
} player_t;

/* All server-side game state in one global struct */
typedef struct {
    grid_t*   grid;                        // the loaded game grid
    player_t* players[26];                 // up to MaxPlayers players
    int       numPlayers;                  // how many players have joined so far
    addr_t    spectator;                   // address of current spectator
    bool      hasSpectator;               // true if a spectator is connected
    int       goldRemaining;               // gold not yet collected
    int       goldPiles[30];              // nugget count for each pile
    int       numPiles;                    // number of piles placed at start
} game_t;

static game_t game;  // the one global variable

/**************** function prototypes ****************/
// Youmi:
static bool parseArgs(int argc, char* argv[], char** mapfile, int* seed);
static void initializeGold(void);
static bool handleMessage(void* arg, const addr_t from, const char* message);
static void handlePlay(const addr_t from, const char* name);
static void handleSpectate(const addr_t from);
static void handleKey(const addr_t from, char key);
static void sendOK(const addr_t to, char letter);
static void sendGrid(const addr_t to);
static void sendGold(const addr_t to, int n, int p, int r);
static void sendDisplay(const addr_t to, const char* displayStr);
static void sendQuit(const addr_t to, const char* explanation);
static void sendError(const addr_t to, const char* explanation);
// Max: 
static bool doMove(player_t* player, int dr, int dc);
static void updateAllClients(void);
static void gameOver(void);
static player_t* findPlayer(const addr_t from);
static void sanitizeName(char* name);


/**************** main ****************/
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

    // initialize logging to stderr
    log_init(stderr);

    // parse and validate arguments
    char* mapfile = NULL;
    int seed = -1;
    if (!parseArgs(argc, argv, &mapfile, &seed)) {
        exit(1);
    }

    // seed the random number generator
    if (seed > 0) {
        srand(seed);
    } else {
        srand(getpid());
    }

    // load the map
    game.grid = grid_load(mapfile);
    if (game.grid == NULL) {
        log_v("server: failed to load map file '%s'", mapfile);
        exit(2);
    }
    log_v("server: map loaded (%d rows x %d cols)",
          grid_getRows(game.grid), grid_getCols(game.grid));

    // initialize game state
    game.numPlayers   = 0;
    game.hasSpectator = false;
    game.goldRemaining = GoldTotal;
    for (int i = 0; i < MaxPlayers; i++) {
        game.players[i] = NULL;
    }

    // drop gold piles onto the map
    initializeGold();
    log_v("server: gold initialized, %d piles, %d nuggets total",
          game.numPiles, GoldTotal);

    // initialize the network and announce port
    int port = message_init(stderr);
    if (port == 0) {
        log_v("server: failed to initialize message module");
        exit(3);
    }
    printf("Ready to play, waiting at port %d\n", port);
    log_v("server: listening on port %d", port);

    // enter the message loop — this runs until gameOver() calls exit()
    message_loop(NULL, 0, NULL, NULL, handleMessage);

    // clean up (normally unreachable — gameOver() calls exit)
    grid_delete(game.grid);
    for (int i = 0; i < game.numPlayers; i++) {
        if (game.players[i] != NULL) {
            free(game.players[i]->name);
            free(game.players[i]->knownMap);
            free(game.players[i]);
        }
    }
    message_done();
    log_done();
    return 0;
}


/**************** parseArgs ****************/
/*
* Validates command-line arguemnts. Sets *maplefile to argv[1]
* and *seed to argv[2] (or -1 if not given). Returns true on 
* success, false on any error. 
*/
static bool
parseArgs(int argc, char* argv[], char** mapfile, int* seed)
{
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: %s map.txt [seed]\n", argv[0]);
        return false;
    }

    *mapfile = argv[1];

    // verify the map file can be opened for reading
    FILE* fp = fopen(*mapfile, "r");
    if (fp == NULL) {
        fprintf(stderr, "server: cannot open map file '%s'\n", *mapfile);
        return false;
    }
    fclose(fp);

    // parse optional seed
    if (argc == 3) {
        *seed = atoi(argv[2]);
        if (*seed <= 0) {
            fprintf(stderr, "server: seed must be a positive integer\n");
            return false;
        }
    } else {
        *seed = -1;
    }

    return true;
}

/**************** initializeGold ****************/
/*
 * Randomly places between GoldMinNumPiles and GoldMaxNumPiles gold piles
 * on empty room spots. Distributes all GoldTotal nuggets across the piles
 * with each pile receiving at least 1 nugget.
 */
static void
initializeGold(void)
{
    // pick a random number of piles
    game.numPiles = GoldMinNumPiles +
                    (rand() % (GoldMaxNumPiles - GoldMinNumPiles + 1));

    // give every pile at least 1 nugget, then distribute the rest randomly
    int remaining = GoldTotal;
    for (int i = 0; i < game.numPiles; i++) {
        game.goldPiles[i] = 1;
        remaining--;
    }
    for (int i = 0; i < remaining; i++) {
        game.goldPiles[rand() % game.numPiles]++;
    }

    // place each pile on a random empty room spot in the display
    for (int i = 0; i < game.numPiles; i++) {
        int r, c;
        if (!grid_randomRoomSpot(game.grid, &r, &c)) {
            log_v("server: not enough room spots for all gold piles");
            break;
        }
        grid_setDisplay(game.grid, r, c, goldPile);
    }

    game.goldRemaining = GoldTotal;
}

/**************** handleMessage ****************/
/*
 * Called by message_loop for every inbound message.
 * Routes to handlePlay, handleSpectate, or handleKey based on message type.
 * Returns false to keep the loop running.
 */
static bool
handleMessage(void* arg, const addr_t from, const char* message)
{
    if (strncmp(message, "PLAY ", strlen("PLAY ")) == 0) {
        handlePlay(from, message + strlen("PLAY "));

    } else if (strcmp(message, "SPECTATE") == 0) {
        handleSpectate(from);

    } else if (strncmp(message, "KEY ", strlen("KEY ")) == 0) {
        handleKey(from, message[strlen("KEY ")]);

    } else {
        log_v("server: malformed message: '%s'", message);
        sendError(from, "unknown message type");
    }

    return false;  // keep looping
}

