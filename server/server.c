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
#define MaxNameLength   50
#define MaxPlayers      26
#define GoldTotal       250
#define GoldMinNumPiles 10
#define GoldMaxNumPiles 30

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
    char*  knownMap;              // per-player terrain memory (passed to grid_buildPlayerDisplay)
} player_t;

/* All server-side game state in one global struct.
 * goldRows and goldCols live here so game remains the one global variable. */
typedef struct {
    grid_t*   grid;                        // the loaded game grid
    player_t* players[MaxPlayers];         // up to MaxPlayers players
    int       numPlayers;                  // how many players have joined so far
    addr_t    spectator;                   // address of current spectator
    bool      hasSpectator;               // true if a spectator is connected
    int       goldRemaining;               // gold not yet collected
    int       goldPiles[GoldMaxNumPiles];  // nugget count for each pile
    int       goldRows[GoldMaxNumPiles];   // row of each gold pile on the map
    int       goldCols[GoldMaxNumPiles];   // col of each gold pile on the map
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
static bool keyToDelta(char key, int* dr, int* dc);
static player_t* findPlayerByLetter(char letter);


/**************** main ****************/
int main(int argc, char* argv[])
{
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
        char buf[256];
        snprintf(buf, sizeof(buf), "server: failed to load map file '%s'", mapfile);
        log_v(buf);
        exit(2);
    }
    {
        char buf[256];
        snprintf(buf, sizeof(buf), "server: map loaded (%d rows x %d cols)",
                 grid_getRows(game.grid), grid_getCols(game.grid));
        log_v(buf);
    }

    // initialize game state
    //making the knownMap for grid the same as base map
    strcpy(game.grid->knownMap, game.grid->baseMap);

    game.numPlayers    = 0;
    game.hasSpectator  = false;
    game.goldRemaining = GoldTotal;
    for (int i = 0; i < MaxPlayers; i++) {
        game.players[i] = NULL;
    }

    // drop gold piles onto the map
    initializeGold();
    {
        char buf[256];
        snprintf(buf, sizeof(buf), "server: gold initialized, %d piles, %d nuggets total",
                 game.numPiles, GoldTotal);
        log_v(buf);
    }

    // initialize the network and announce port
    int port = message_init(stderr);
    if (port == 0) {
        log_v("server: failed to initialize message module");
        exit(3);
    }
    printf("Ready to play, waiting at port %d\n", port);
    {
        char buf[64];
        snprintf(buf, sizeof(buf), "server: listening on port %d", port);
        log_v(buf);
    }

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
static bool
parseArgs(int argc, char* argv[], char** mapfile, int* seed)
{
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: %s map.txt [seed]\n", argv[0]);
        return false;
    }

    *mapfile = argv[1];

    FILE* fp = fopen(*mapfile, "r");
    if (fp == NULL) {
        fprintf(stderr, "server: cannot open map file '%s'\n", *mapfile);
        return false;
    }
    fclose(fp);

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
static void
initializeGold(void)
{
    game.numPiles = GoldMinNumPiles +
                    (rand() % (GoldMaxNumPiles - GoldMinNumPiles + 1));

    int remaining = GoldTotal;
    for (int i = 0; i < game.numPiles; i++) {
        game.goldPiles[i] = 1;
        remaining--;
    }
    for (int i = 0; i < remaining; i++) {
        game.goldPiles[rand() % game.numPiles]++;
    }

    for (int i = 0; i < game.numPiles; i++) {
        int r, c;
        if (!grid_randomRoomSpot(game.grid, &r, &c)) {
            log_v("server: not enough room spots for all gold piles");
            break;
        }
        grid_setDisplay(game.grid, r, c, goldPile);
        game.goldRows[i] = r;
        game.goldCols[i] = c;
    }

    game.goldRemaining = GoldTotal;
}

/**************** handleMessage ****************/
static bool
handleMessage(void* arg, const addr_t from, const char* message)
{
    (void)arg;

    if (strncmp(message, "PLAY ", strlen("PLAY ")) == 0) {
        handlePlay(from, message + strlen("PLAY "));

    } else if (strcmp(message, "SPECTATE") == 0) {
        handleSpectate(from);

    } else if (strncmp(message, "KEY ", strlen("KEY ")) == 0) {
        handleKey(from, message[strlen("KEY ")]);

    } else {
        char buf[512];
        snprintf(buf, sizeof(buf), "server: malformed message: '%s'", message);
        log_v(buf);
        sendError(from, "unknown message type");
    }

    return false;
}

/**************** handlePlay ****************/
static void
handlePlay(const addr_t from, const char* name)
{
    if (game.numPlayers >= MaxPlayers) {
        sendQuit(from, "Game is full: no more players can join.");
        return;
    }

    if (name == NULL || *name == '\0') {
        sendQuit(from, "Sorry - you must provide player's name.");
        return;
    }

    char clean[MaxNameLength + 1];
    strncpy(clean, name, MaxNameLength);
    clean[MaxNameLength] = '\0';
    sanitizeName(clean);

    bool nonblank = false;
    for (int i = 0; clean[i] != '\0'; i++) {
        if (!isspace((unsigned char)clean[i])) {
            nonblank = true;
            break;
        }
    }
    if (!nonblank) {
        sendQuit(from, "Sorry - you must provide player's name.");
        return;
    }

    player_t* player = calloc(1, sizeof(player_t));
    if (player == NULL) {
        sendQuit(from, "server error allocating player");
        return;
    }

    player->name = malloc(strlen(clean) + 1);
    if (player->name == NULL) {
        free(player);
        sendQuit(from, "server error allocating player name");
        return;
    }
    strcpy(player->name, clean);

    player->letter = 'A' + game.numPlayers;
    player->addr   = from;
    player->purse  = 0;
    player->active = true;

    if (!grid_randomRoomSpot(game.grid, &player->row, &player->col)) {
        free(player->name);
        free(player);
        sendQuit(from, "server could not place player");
        return;
    }

    // allocate per-player knownMap — all spaces with newlines, passed to grid_buildPlayerDisplay
    int nrows  = grid_getRows(game.grid);
    int ncols  = grid_getCols(game.grid);
    int mapLen = nrows * (ncols + 1) + 1;

    player->knownMap = malloc(mapLen);
    if (player->knownMap == NULL) {
        free(player->name);
        free(player);
        sendQuit(from, "server error allocating knownMap");
        return;
    }

    memset(player->knownMap, ' ', mapLen - 1);
    for (int r = 0; r < nrows; r++) {
        player->knownMap[r * (ncols + 1) + ncols] = '\n';
    }
    player->knownMap[mapLen - 1] = '\0';

    game.players[game.numPlayers] = player;
    game.numPlayers++;

    grid_setDisplay(game.grid, player->row, player->col, player->letter);

    sendOK(from, player->letter);
    sendGrid(from);
    sendGold(from, 0, 0, game.goldRemaining);

    // use grid module to build personalized display
    char* display = grid_buildPlayerDisplay(game.grid,
                                             player->row, player->col,
                                             player->knownMap,
                                             player->letter);
    if (display != NULL) {
        sendDisplay(from, display);
        free(display);
    }

    // update spectator when a new player joins
    if (game.hasSpectator) {
        char* sdisplay = grid_buildSpectatorDisplay(game.grid);
        if (sdisplay != NULL) {
            sendDisplay(game.spectator, sdisplay);
            free(sdisplay);
        }
    }

    {
        char buf[256];
        snprintf(buf, sizeof(buf), "server: player %c joined as '%s'",
                 player->letter, player->name);
        log_v(buf);
    }
}

/**************** handleSpectate ****************/
static void
handleSpectate(const addr_t from)
{
    if (game.hasSpectator) {
        sendQuit(game.spectator, "You have been replaced by a new spectator.");
    }

    game.spectator    = from;
    game.hasSpectator = true;

    sendGrid(from);
    sendGold(from, 0, 0, game.goldRemaining);

    char* display = grid_buildSpectatorDisplay(game.grid);
    if (display != NULL) {
        sendDisplay(from, display);
        free(display);
    }

    log_v("server: spectator connected");
}

/**************** handleKey ****************/
static void
handleKey(const addr_t from, char key)
{
    // spectator handling
    if (game.hasSpectator && message_eqAddr(game.spectator, from)) {
        if (key == 'Q') {
            sendQuit(from, "Thanks for watching!");
            game.hasSpectator = false;
        } else {
            sendError(from, "spectators can only press Q");
        }
        return;
    }

    player_t* player = findPlayer(from);
    if (player == NULL) {
        sendError(from, "unrecognized client");
        return;
    }

    if (!player->active) {
        return;
    }

    if (key == 'Q') {
        player->active = false;
        grid_setDisplay(game.grid, player->row, player->col,
                        grid_baseChar(game.grid, player->row, player->col));
        sendQuit(from, "Thanks for playing!");
        updateAllClients();
        return;
    }

    int dr = 0;
    int dc = 0;
    if (!keyToDelta(key, &dr, &dc)) {
        sendError(from, "unknown keystroke");
        return;
    }

    // sprint if uppercase, single step if lowercase
    if (isupper((unsigned char)key)) {
        while (doMove(player, dr, dc)) {
            // keep moving until blocked
            updateAllClients();
        }
    } else {
        doMove(player, dr, dc);
    }

    if (game.goldRemaining == 0) {
        gameOver();
    } else {
        updateAllClients();
    }
}

/**************** doMove ****************/
static bool
doMove(player_t* player, int dr, int dc)
{
    if (player == NULL) return false;

    int nr = player->row + dr;
    int nc = player->col + dc;

    if (nr < 0 || nr >= grid_getRows(game.grid) ||
        nc < 0 || nc >= grid_getCols(game.grid)) {
        return false;
    }

    char base   = grid_baseChar(game.grid, nr, nc);
    char target = grid_displayChar(game.grid, nr, nc);

    bool occupiable = (base == roomSpot || base == passageSpot);
    if (!occupiable) return false;

    int oldRow = player->row;
    int oldCol = player->col;

    // collect gold if present
    if (target == goldPile) {
        int pileIndex = -1;
        for (int i = 0; i < game.numPiles; i++) {
            if (game.goldPiles[i] > 0 &&
                game.goldRows[i] == nr &&
                game.goldCols[i] == nc) {
                pileIndex = i;
                break;
            }
        }

        if (pileIndex < 0) {
            char buf[128];
            snprintf(buf, sizeof(buf),
                     "server: warning - gold pile at (%d,%d) not found in table",
                     nr, nc);
            log_v(buf);
        } else {
            int nuggets = game.goldPiles[pileIndex];
            game.goldPiles[pileIndex] = 0;

            player->purse      += nuggets;
            game.goldRemaining -= nuggets;

            for (int i = 0; i < game.numPlayers; i++) {
                if (game.players[i] != NULL && game.players[i]->active) {
                    if (game.players[i] == player) {
                        sendGold(game.players[i]->addr, nuggets,
                                 game.players[i]->purse, game.goldRemaining);
                    } else {
                        sendGold(game.players[i]->addr, 0,
                                 game.players[i]->purse, game.goldRemaining);
                    }
                }
            }
            if (game.hasSpectator) {
                sendGold(game.spectator, 0, 0, game.goldRemaining);
            }
        }
    }

    // swap with another player if present
    if (target >= 'A' && target <= 'Z') {
        player_t* other = findPlayerByLetter(target);
        if (other != NULL && other->active) {
            other->row = oldRow;
            other->col = oldCol;
            grid_setDisplay(game.grid, oldRow, oldCol, other->letter);
        }
    } else {
        grid_setDisplay(game.grid, oldRow, oldCol,
                        grid_baseChar(game.grid, oldRow, oldCol));
    }

    player->row = nr;
    player->col = nc;
    grid_setDisplay(game.grid, nr, nc, player->letter);

    return true;
}

/**************** updateAllClients ****************/
static void
updateAllClients(void)
{
    for (int i = 0; i < game.numPlayers; i++) {
        if (game.players[i] != NULL && game.players[i]->active) {
            // use grid module to build personalized display for each player
            char* display = grid_buildPlayerDisplay(game.grid,
                                                     game.players[i]->row,
                                                     game.players[i]->col,
                                                     game.players[i]->knownMap,
                                                     game.players[i]->letter);
            if (display != NULL) {
                sendDisplay(game.players[i]->addr, display);
                free(display);
            }
        }
    }

    if (game.hasSpectator) {
        char* display = grid_buildSpectatorDisplay(game.grid);
        if (display != NULL) {
            sendDisplay(game.spectator, display);
            free(display);
        }
    }
}

/**************** gameOver ****************/
static void
gameOver(void)
{
    char summary[4096];
    summary[0] = '\0';

    strncat(summary, "GAME OVER:\n", sizeof(summary) - strlen(summary) - 1);

    for (int i = 0; i < game.numPlayers; i++) {
        if (game.players[i] != NULL) {
            char line[256];
            snprintf(line, sizeof(line), "%c %4d %s\n",
                     game.players[i]->letter,
                     game.players[i]->purse,
                     game.players[i]->name);
            strncat(summary, line, sizeof(summary) - strlen(summary) - 1);
        }
    }

    for (int i = 0; i < game.numPlayers; i++) {
        if (game.players[i] != NULL && game.players[i]->active) {
            sendQuit(game.players[i]->addr, summary);
        }
    }
    if (game.hasSpectator) {
        sendQuit(game.spectator, summary);
    }

    printf("%s", summary);

    grid_delete(game.grid);
    for (int i = 0; i < game.numPlayers; i++) {
        if (game.players[i] != NULL) {
            free(game.players[i]->name);
            free(game.players[i]->knownMap);
            free(game.players[i]);
            game.players[i] = NULL;
        }
    }

    message_done();
    log_done();
    exit(0);
}

/**************** findPlayer ****************/
static player_t*
findPlayer(const addr_t from)
{
    for (int i = 0; i < game.numPlayers; i++) {
        if (game.players[i] != NULL &&
            message_eqAddr(game.players[i]->addr, from)) {
            return game.players[i];
        }
    }
    return NULL;
}

/**************** findPlayerByLetter ****************/
static player_t*
findPlayerByLetter(char letter)
{
    for (int i = 0; i < game.numPlayers; i++) {
        if (game.players[i] != NULL &&
            game.players[i]->letter == letter) {
            return game.players[i];
        }
    }
    return NULL;
}

/**************** sanitizeName ****************/
static void
sanitizeName(char* name)
{
    if (name == NULL) return;

    for (int i = 0; name[i] != '\0' && i < MaxNameLength; i++) {
        if (!isgraph((unsigned char)name[i]) &&
            !isblank((unsigned char)name[i])) {
            name[i] = '_';
        }
    }
    name[MaxNameLength] = '\0';
}

/**************** keyToDelta ****************/
static bool
keyToDelta(char key, int* dr, int* dc)
{
    if (dr == NULL || dc == NULL) return false;

    switch (tolower((unsigned char)key)) {
        case 'h': *dr =  0; *dc = -1; return true;
        case 'l': *dr =  0; *dc =  1; return true;
        case 'j': *dr =  1; *dc =  0; return true;
        case 'k': *dr = -1; *dc =  0; return true;
        case 'y': *dr = -1; *dc = -1; return true;
        case 'u': *dr = -1; *dc =  1; return true;
        case 'b': *dr =  1; *dc = -1; return true;
        case 'n': *dr =  1; *dc =  1; return true;
        default:              return false;
    }
}

/**************** sendOK ****************/
static void
sendOK(const addr_t to, char letter)
{
    char msg[32];
    snprintf(msg, sizeof(msg), "OK %c", letter);
    message_send(to, msg);
}

/**************** sendGrid ****************/
static void
sendGrid(const addr_t to)
{
    char msg[64];
    snprintf(msg, sizeof(msg), "GRID %d %d",
             grid_getRows(game.grid), grid_getCols(game.grid));
    message_send(to, msg);
}

/**************** sendGold ****************/
static void
sendGold(const addr_t to, int n, int p, int r)
{
    char msg[64];
    snprintf(msg, sizeof(msg), "GOLD %d %d %d", n, p, r);
    message_send(to, msg);
}

/**************** sendDisplay ****************/
static void
sendDisplay(const addr_t to, const char* displayStr)
{
    if (displayStr == NULL) return;

    size_t len = strlen("DISPLAY\n") + strlen(displayStr) + 1;
    char*  msg = malloc(len);
    if (msg == NULL) return;

    snprintf(msg, len, "DISPLAY\n%s", displayStr);
    message_send(to, msg);
    free(msg);
}

/**************** sendQuit ****************/
static void
sendQuit(const addr_t to, const char* explanation)
{
    if (explanation == NULL) explanation = "";

    size_t len = strlen("QUIT ") + strlen(explanation) + 1;
    char*  msg = malloc(len);
    if (msg == NULL) return;

    snprintf(msg, len, "QUIT %s", explanation);
    message_send(to, msg);
    free(msg);
}

/**************** sendError ****************/
static void
sendError(const addr_t to, const char* explanation)
{
    if (explanation == NULL) explanation = "";

    size_t len = strlen("ERROR ") + strlen(explanation) + 1;
    char*  msg = malloc(len);
    if (msg == NULL) return;

    snprintf(msg, len, "ERROR %s", explanation);
    message_send(to, msg);
    free(msg);
}
