#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ncurses.h>
#include "../support/message.h"
#include "../support/log.h"

/**************** global state ****************/
typedef struct {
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

static client_state_t state;

/**************** function prototypes ****************/
static bool handleInput(void* arg);
static bool handleMessage(void* arg, const addr_t from, const char* message);
static void parseOK(const char* message);
static void parseGRID(const char* message);
static void parseGOLD(const char* message);
static void parseDISPLAY(const char* message);
static void parseQUIT(const char* message);
static void parseERROR(const char* message);
static void updateStatusLine(void);
static void initDisplay(void);
static void cleanupDisplay(void);

/**************** main ****************/
int main(const int argc, char* argv[])
{
    // validate arguments
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: %s hostname port [playername]\n", argv[0]);
        return 1;
    }

    // initialize state
    memset(&state, 0, sizeof(state));
    state.isPlayer = (argc == 4);
    state.playerName = (argc == 4) ? argv[3] : NULL;

    // initialize message module
    if (message_init(NULL) == 0) {
        fprintf(stderr, "Failed to initialize message module\n");
        return 2;
    }

    // set up server address
    const char* hostname = argv[1];
    const char* port = argv[2];
    if (!message_setAddr(hostname, port, &state.serverAddr)) {
        fprintf(stderr, "Failed to set server address for %s:%s\n", hostname, port);
        message_done();
        return 3;
    }

    // send join message to server
    if (state.isPlayer) {
        char msg[message_MaxBytes];
        snprintf(msg, sizeof(msg), "PLAY %s", state.playerName);
        message_send(state.serverAddr, msg);
    } else {
        message_send(state.serverAddr, "SPECTATE");
    }

    // initialize ncurses
    initDisplay();

    // start message loop
    message_loop(NULL, 0, NULL, handleInput, handleMessage);

    // cleanup
    cleanupDisplay();
    message_done();
    return 0;
}

/**************** initDisplay ****************/
static void initDisplay(void)
{
    initscr();              // initialize ncurses
    cbreak();               // disable line buffering
    noecho();               // don't echo keystrokes
    keypad(stdscr, true);   // enable special keys
    curs_set(0);            // hide cursor
    refresh();
}

/**************** cleanupDisplay ****************/
static void cleanupDisplay(void)
{
    endwin();
}

/**************** handleInput ****************/
static bool handleInput(void* arg)
{
    int ch = getch();

    if (ch == ERR) {
        return false;
    }

    // send keystroke to server
    char msg[message_MaxBytes];
    snprintf(msg, sizeof(msg), "KEY %c", ch);
    message_send(state.serverAddr, msg);

    return false; // keep looping
}

/**************** handleMessage ****************/
static bool handleMessage(void* arg, const addr_t from, const char* message)
{
    if (message == NULL) {
        return false;
    }

    if (strncmp(message, "OK ", 3) == 0) {
        parseOK(message);
    } else if (strncmp(message, "GRID ", 5) == 0) {
        parseGRID(message);
    } else if (strncmp(message, "GOLD ", 5) == 0) {
        parseGOLD(message);
    } else if (strncmp(message, "DISPLAY\n", 8) == 0) {
        parseDISPLAY(message);
    } else if (strncmp(message, "QUIT ", 5) == 0) {
        parseQUIT(message);
        return true; // stop message loop
    } else if (strncmp(message, "ERROR ", 6) == 0) {
        parseERROR(message);
    } else {

        log_v(message);
    }

    return false; // keep looping
}

/**************** parseOK ****************/
static void parseOK(const char* message)
{
    // message format: "OK X" where X is the player's letter
    char id;
    if (sscanf(message, "OK %c", &id) == 1) {
        state.playerID = id;
    }
}

/**************** parseGRID ****************/
static void parseGRID(const char* message)
{
    // message format: "GRID nrows ncols"
    int nrows, ncols;
    if (sscanf(message, "GRID %d %d", &nrows, &ncols) == 2) {
        state.nrows = nrows;
        state.ncols = ncols;

        // check terminal is big enough
        int screenrows, screencols;
        getmaxyx(stdscr, screenrows, screencols);

        // +1 for status line
        while (screenrows < nrows + 1 || screencols < ncols) {
            clear();
            mvprintw(0, 0, "Please resize your terminal to at least %d rows and %d cols", 
                     nrows + 1, ncols);
            refresh();
            // wait for resize
            getch();
            getmaxyx(stdscr, screenrows, screencols);
        }
    }
}

/**************** parseGOLD ****************/
static void parseGOLD(const char* message)
{
    // message format: "GOLD n p r"
    int n, p, r;
    if (sscanf(message, "GOLD %d %d %d", &n, &p, &r) == 3) {
        state.gold_justFound = n;
        state.gold_collected = p;
        state.gold_remaining = r;
        updateStatusLine();
    }
}

/**************** parseDISPLAY ****************/
static void parseDISPLAY(const char* message)
{
    // message format: "DISPLAY\n" followed by the map string
    const char* display = message + 8; // skip "DISPLAY\n"

    // print map starting at row 1 (row 0 is status line)
    int row = 1;
    int col = 0;
    for (const char* p = display; *p != '\0'; p++) {
        if (*p == '\n') {
            row++;
            col = 0;
        } else {
            mvaddch(row, col, *p);
            col++;
        }
    }
    updateStatusLine();
    refresh();
}

/**************** parseQUIT ****************/
static void parseQUIT(const char* message)
{
    // message format: "QUIT explanation"
    cleanupDisplay();
    // print explanation to stdout
    const char* explanation = message + 5; // skip "QUIT "
    printf("%s\n", explanation);
}

/**************** parseERROR ****************/
static void parseERROR(const char* message)
{
    // message format: "ERROR explanation"
    const char* explanation = message + 6; // skip "ERROR "
    // display error on status line temporarily
    mvprintw(0, 0, "ERROR: %s", explanation);
    clrtoeol();
    refresh();
}

/**************** updateStatusLine ****************/
static void updateStatusLine(void)
{
    move(0, 0);
    clrtoeol();

    if (state.isPlayer) {
        if (state.gold_justFound > 0) {
            mvprintw(0, 0, "Player %c has %d nuggets (%d nuggets unclaimed). GOLD received: %d",
                     state.playerID, state.gold_collected, 
                     state.gold_remaining, state.gold_justFound);
        } else {
            mvprintw(0, 0, "Player %c has %d nuggets (%d nuggets unclaimed).",
                     state.playerID, state.gold_collected, state.gold_remaining);
        }
    } else {
        mvprintw(0, 0, "Spectator: %d nuggets unclaimed.", state.gold_remaining);
    }

    refresh();
}