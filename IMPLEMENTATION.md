# CS50 Nuggets
## Implementation Spec
### Team 2, Winter, 2026

According to the [Requirements Spec](REQUIREMENTS.md), the Nuggets game requires two standalone programs: a client and a server.
Our design also includes a `grid` module.
We describe each program and module separately.
We do not describe the `support` library nor the modules that enable features that go beyond the spec.
We avoid repeating information that is provided in the requirements spec.

## Plan for division of labor

- **Kenna** writes the `grid` module (`grid.c`, `grid.h`) and is responsible for unit testing it.
- **Youmi** writes the server setup and networking: argument parsing, gold initialization, the message loop, and all message-sending helper functions (`sendOK`, `sendGrid`, `sendGold`, `sendDisplay`, `sendQuit`, `sendError`), and player/spectator join and quit logic.
- **Max** writes the server game logic: `handleKey`, `doMove`, `updateAllClients`, `gameOver`, `findPlayer`, and `sanitizeName`. Person 3 is also responsible for server integration testing.
- **Aikins** writes the entire `client` program and is responsible for client integration testing and system testing with client and server together.

All four members share responsibility for documentation. Each person documents the functions they write.

---

## Player

### Data structures

The client maintains a single global struct that holds all runtime state needed to render the display and respond to server messages.

```c
typedef struct {
    addr_t  serverAddr;      // network address of the server
    char    playerLetter;    // this player's assigned letter, or '\0' if spectator
    bool    isPlayer;        // true if joined as player, false if spectator
    int     nrows;           // grid rows received from server via GRID message
    int     ncols;           // grid columns received from server via GRID message
    int     purse;           // number of gold nuggets collected (player only)
    int     goldRemaining;   // total gold still unclaimed in the game
    int     goldJustFound;   // nuggets found in the most recent move (0 if none)
    char    statusMsg[256];  // temporary extra message shown on status line
} clientState_t;

static clientState_t cs;    // the one global variable in client.c
```

### Definition of function prototypes

A function to parse the command-line arguments, determine whether joining as player or spectator, and store the server address.

```c
static bool parseArgs(int argc, char* argv[],
                      char** hostname, int* port, char** playername);
```

A function to initialize ncurses and enforce that the terminal window is large enough for the grid.

```c
static void initDisplay(void);
```

A function called by the message module whenever a message arrives from the server; routes to the appropriate sub-handler.

```c
static bool handleMessage(void* arg, const addr_t from, const char* message);
```

A function to handle an `OK` message and store the assigned player letter.

```c
static void handleOK(const char* message);
```

A function to handle a `GRID` message, storing nrows and ncols and re-checking window size.

```c
static void handleGrid(const char* message);
```

A function to handle a `GOLD` message, updating purse and gold remaining and optionally setting a status note.

```c
static void handleGold(const char* message);
```

A function to handle a `DISPLAY` message by rendering the grid string to the ncurses screen.

```c
static void handleDisplay(const char* displayStr);
```

A function to handle a `QUIT` message by tearing down ncurses, printing the explanation, and exiting.

```c
static void handleQuit(const char* explanation);
```

A function to handle an `ERROR` message by showing the explanation on the status line.

```c
static void handleError(const char* explanation);
```

A function to redraw the top status line with current game state and any temporary message.

```c
static void refreshStatus(void);
```

A function called by the message module when stdin is ready; reads one keystroke and forwards it to the server.

```c
static bool handleInput(void* arg);
```

### Detailed pseudo code

#### `main`:

	call parseArgs(); exit non-zero on failure
	call initDisplay()
	initialize message module; exit non-zero on failure
	if playername provided
		cs.isPlayer = true
		send "PLAY <playername>" to serverAddr
	else
		cs.isPlayer = false
		send "SPECTATE" to serverAddr
	enter message_loop(stdin=true, handleMessage, handleInput)
	endwin()
	exit 0

#### `parseArgs`:

	if argc < 3 or argc > 4: print usage to stderr, return false
	*hostname = argv[1]
	*port = atoi(argv[2])
	if *port <= 0: log error, return false
	if argc == 4: *playername = argv[3]
	else: *playername = NULL
	return true

#### `initDisplay`:

	call initscr(), cbreak(), noecho()
	while LINES < cs.nrows + 1 or COLS < cs.ncols
		clear screen
		print message asking user to enlarge window to required dimensions
		getch()

#### `handleMessage`:

	if message starts with "OK ":      call handleOK(message)
	else if starts with "GRID ":       call handleGrid(message)
	else if starts with "GOLD ":       call handleGold(message)
	else if starts with "DISPLAY\n":   call handleDisplay(message + strlen("DISPLAY\n"))
	else if starts with "QUIT ":       call handleQuit(message + strlen("QUIT "))
	else if starts with "ERROR ":      call handleError(message + strlen("ERROR "))
	else
		set cs.statusMsg = "malformed message from server"
		call refreshStatus()
	return false

#### `handleOK`:

	sscanf(message, "OK %c", &cs.playerLetter)

#### `handleGrid`:

	sscanf(message, "GRID %d %d", &cs.nrows, &cs.ncols)
	call initDisplay() to re-check window size now that dimensions are known

#### `handleGold`:

	sscanf(message, "GOLD %d %d %d", &n, &p, &r)
	cs.purse = p
	cs.goldRemaining = r
	if n > 0
		cs.goldJustFound = n
		snprintf(cs.statusMsg, sizeof(cs.statusMsg), "GOLD received: %d", n)
	call refreshStatus()

#### `handleDisplay`:

	for r from 0 to cs.nrows - 1
		for c from 0 to cs.ncols - 1
			ch = displayStr[r * (cs.ncols + 1) + c]   // +1 accounts for newline
			mvaddch(r + 1, c, ch)                      // row 0 is reserved for status line
	call refreshStatus()
	call refresh()

#### `handleQuit`:

	endwin()
	printf("%s\n", explanation)
	return true

#### `handleError`:

	strncpy(cs.statusMsg, explanation, sizeof(cs.statusMsg) - 1)
	call refreshStatus()

#### `refreshStatus`:

	move(0, 0); clrtoeol()
	if cs.isPlayer
		print "Player <letter> has <purse> nuggets (<goldRemaining> nuggets unclaimed)."
	else
		print "Spectator: <goldRemaining> nuggets unclaimed."
	if cs.statusMsg is non-empty
		print cs.statusMsg right-aligned on the same line
		clear cs.statusMsg after rendering
	call refresh()

#### `handleInput`:

	ch = getch()
	if ch == EOF or ch == 'Q'
		message_send(cs.serverAddr, "KEY Q")
		return true
	snprintf(buf, sizeof(buf), "KEY %c", ch)
	message_send(cs.serverAddr, buf)
	return false

---

## Server

### Data structures

The server maintains a single global struct holding all runtime game state.

```c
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
```

Each connected player is represented by a `player_t`:

```c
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
```

### Definition of function prototypes

A function to parse the command-line arguments, verify the map file, and handle the optional random seed.

```c
static bool parseArgs(int argc, char* argv[], char** mapfile, int* seed);
```

A function to randomly drop gold piles onto room spots at game start.

```c
static void initializeGold(void);
```

A function called by the message module for every inbound message; routes to the correct sub-handler.

```c
static bool handleMessage(void* arg, const addr_t from, const char* message);
```

A function to handle a `PLAY` message — validate the name, create a player, place them on the map, and send initial state.

```c
static void handlePlay(const addr_t from, const char* name);
```

A function to handle a `SPECTATE` message — replace any existing spectator and send initial state.

```c
static void handleSpectate(const addr_t from);
```

A function to handle a `KEY` message — route to movement, sprint, or quit behavior.

```c
static void handleKey(const addr_t from, char key);
```

A function to attempt one step for a player in direction (dr, dc), handling gold collection and player swapping.

```c
static bool doMove(player_t* player, int dr, int dc);
```

A function to rebuild and send a fresh `DISPLAY` message to every active player and the spectator.

```c
static void updateAllClients(void);
```

A function to build the game-over summary, broadcast `QUIT` to all clients, print the summary, and exit.

```c
static void gameOver(void);
```

Helper functions that construct and send each message type:

```c
static void sendOK(const addr_t to, char letter);
static void sendGrid(const addr_t to);
static void sendGold(const addr_t to, int n, int p, int r);
static void sendDisplay(const addr_t to, const char* displayStr);
static void sendQuit(const addr_t to, const char* explanation);
static void sendError(const addr_t to, const char* explanation);
```

A function to locate a player struct by network address; returns NULL if not found.

```c
static player_t* findPlayer(const addr_t from);
```

A function to sanitize an incoming player name per spec: truncate to `MaxNameLength` and replace invalid characters with `_`.

```c
static void sanitizeName(char* name);
```

### Detailed pseudo code

#### `main`:

	call parseArgs(); exit non-zero on failure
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

#### `parseArgs`:

	validate commandline
	verify map file can be opened for reading
	if seed provided
		verify it is a valid seed number
		seed the random-number generator with that seed
	else
		seed the random-number generator with getpid()

#### `initializeGold`:

	numPiles = random number in [GoldMinNumPiles, GoldMaxNumPiles]
	distribute GoldTotal nuggets randomly across numPiles piles (each pile >= 1)
	for each pile i
		pick a random empty room spot (r, c) via grid_randomRoomSpot()
		set display character at (r, c) to '*'
		record pile size in game.goldPiles[i]
	game.goldRemaining = GoldTotal

#### `handleMessage`:

	if message starts with "PLAY "
		call handlePlay(from, message + strlen("PLAY "))
	else if message equals "SPECTATE"
		call handleSpectate(from)
	else if message starts with "KEY "
		call handleKey(from, message[strlen("KEY ")])
	else
		log malformed message
		call sendError(from, "unknown message type")
	return false

#### `handlePlay`:

	if game.numPlayers >= MaxPlayers
		call sendQuit(from, "Game is full: no more players can join.")
		return
	call sanitizeName(name)
	if name is empty after sanitization
		call sendQuit(from, "Sorry - you must provide player's name.")
		return
	allocate new player_t
	assign letter = 'A' + game.numPlayers
	store name, addr=from, purse=0, active=true
	allocate knownMap string (all spaces, same length as grid base)
	call grid_randomRoomSpot() to get starting (row, col)
	set display character at (row, col) to player letter
	store in game.players[game.numPlayers++]
	call sendOK(from, letter)
	call sendGrid(from)
	call sendGold(from, 0, 0, game.goldRemaining)
	build displayStr via grid_buildPlayerDisplay()
	call sendDisplay(from, displayStr); free(displayStr)

#### `handleSpectate`:

	if game.hasSpectator
		call sendQuit(game.spectator, "You have been replaced by a new spectator.")
	game.spectator = from
	game.hasSpectator = true
	call sendGrid(from)
	call sendGold(from, 0, 0, game.goldRemaining)
	build displayStr via grid_buildSpectatorDisplay()
	call sendDisplay(from, displayStr); free(displayStr)

#### `handleKey`:

	player = findPlayer(from)
	if player == NULL
		if from is game.spectator
			if key == 'Q'
				call sendQuit(from, "Thanks for watching!")
				game.hasSpectator = false
			else
				call sendError(from, "spectators can only press Q")
		else
			call sendError(from, "unrecognized client")
		return
	if player->active is false: return
	if key == 'Q'
		player->active = false
		set display at (player->row, player->col) to base char
		call sendQuit(from, "Thanks for playing!")
		call updateAllClients()
		return
	determine (dr, dc) from key:
		'h'->(0,-1), 'l'->(0,+1), 'j'->(+1,0), 'k'->(-1,0)
		'y'->(-1,-1), 'u'->(-1,+1), 'b'->(+1,-1), 'n'->(+1,+1)
	if key is uppercase (sprint)
		repeatedly call doMove(player, dr, dc) until it returns false
	else
		call doMove(player, dr, dc) once
	if key is not recognized
		call sendError(from, "unknown keystroke")
		return
	if game.goldRemaining == 0: call gameOver()
	else: call updateAllClients()

#### `doMove`:

	nr = player->row + dr
	nc = player->col + dc
	if grid_isOccupiable(game.grid, nr, nc) is false: return false
	if grid_displayChar(game.grid, nr, nc) == '*'
		get nugget count n for pile at (nr, nc)
		player->purse += n
		game.goldRemaining -= n
		set display at (nr, nc) to base room spot char
		for each active player p
			if p == player: sendGold(p->addr, n, p->purse, game.goldRemaining)
			else: sendGold(p->addr, 0, p->purse, game.goldRemaining)
		if game.hasSpectator: sendGold(game.spectator, 0, 0, game.goldRemaining)
	if grid_displayChar(game.grid, nr, nc) is a letter 'A'..'Z'
		other = find player with that letter
		set display at (nr, nc) to player->letter
		set display at (player->row, player->col) to other->letter
		other->row = player->row; other->col = player->col
	else
		set display at (player->row, player->col) to base char
		set display at (nr, nc) to player->letter
	player->row = nr; player->col = nc
	return true

#### `updateAllClients`:

	for each player p in game.players where p->active is true
		displayStr = grid_buildPlayerDisplay(game.grid, p->row, p->col, p->knownMap, p->letter)
		call sendDisplay(p->addr, displayStr)
		free(displayStr)
	if game.hasSpectator
		displayStr = grid_buildSpectatorDisplay(game.grid)
		call sendDisplay(game.spectator, displayStr)
		free(displayStr)

#### `gameOver`:

	build summary string: "GAME OVER:\n"
	for each player p in game.players in letter order
		append "<letter>  <purse>  <name>\n" to summary
	for each active player p: call sendQuit(p->addr, summary)
	if game.hasSpectator: call sendQuit(game.spectator, summary)
	printf("%s", summary)
	grid_delete(game.grid)
	for each player: free name, knownMap, player struct
	free(summary)
	exit 0

#### `findPlayer`:

	for i from 0 to game.numPlayers - 1
		if message_eqAddr(game.players[i]->addr, from)
			return game.players[i]
	return NULL

#### `sanitizeName`:

	truncate name to MaxNameLength characters if longer
	for each character c in name
		if not isgraph(c) and not isblank(c): replace c with '_'

---

## Grid module

### Data structures

The grid module stores two parallel string representations of the map and its dimensions. Both strings are flat character arrays of length `nrows * (ncols + 1)` to include a newline after each row, enabling direct printing.

```c
typedef struct {
    char* base;     // original map as loaded from file; never modified after load
    char* display;  // live map with current player positions and gold piles overlaid
    int   nrows;    // number of rows in the grid
    int   ncols;    // number of columns in the grid
} grid_t;
```

`base` is used exclusively for visibility calculations; `display` is updated on every move or gold collection event.

### Definition of function prototypes

A function to load a map file and return a new `grid_t`; infers `nrows` and `ncols` from the file. Returns NULL on error.

```c
grid_t* grid_load(const char* mapfile);
```

A function to free all memory associated with a grid.

```c
void grid_delete(grid_t* grid);
```

Functions to retrieve grid dimensions.

```c
int grid_getRows(grid_t* grid);
int grid_getCols(grid_t* grid);
```

Functions to read individual characters from the base and display maps.

```c
char grid_baseChar(grid_t* grid, int r, int c);
char grid_displayChar(grid_t* grid, int r, int c);
```

A function to write a character to the live display at (r, c).

```c
void grid_setDisplay(grid_t* grid, int r, int c, char ch);
```

Functions to classify gridpoints by type.

```c
bool grid_isRoomSpot(grid_t* grid, int r, int c);
bool grid_isSpot(grid_t* grid, int r, int c);
bool grid_isOccupiable(grid_t* grid, int r, int c);
```

A function to pick a random room spot that is currently empty in the live display; sets `*r` and `*c` on success.

```c
bool grid_randomRoomSpot(grid_t* grid, int* r, int* c);
```

A function to compute all gridpoints visible from (pr, pc) using the line-segment algorithm from the Requirements Spec. Returns a heap-allocated boolean array of size `nrows*ncols`; caller must free.

```c
bool* grid_computeVisible(grid_t* grid, int pr, int pc);
```

A function to build the display string for a specific player, updating `knownMap` in place. Returns a newly allocated string; caller must free.

```c
char* grid_buildPlayerDisplay(grid_t* grid, int pr, int pc,
                               char* knownMap, char playerLetter);
```

A function to build the full display string for the spectator (a copy of the live display). Returns a newly allocated string; caller must free.

```c
char* grid_buildSpectatorDisplay(grid_t* grid);
```

### Detailed pseudo code

#### `grid_load`:

	open mapfile for reading; return NULL on failure
	read all lines; determine ncols from length of first line
	count lines to determine nrows
	allocate base string of length nrows * (ncols + 1) + 1
	copy file contents into base, preserving newlines after each row
	allocate display as a duplicate of base
	set grid->nrows, grid->ncols, grid->base, grid->display
	close file; return grid

#### `grid_computeVisible`:

	allocate boolean array visible[nrows * ncols], all initialized to false
	for each gridpoint (r, c) in the grid
		blocked = false
		for each row ri strictly between pr and r
			exact_col = pc + (double)(ri - pr) * (c - pc) / (r - pr)
			if exact_col is exactly an integer
				if grid_baseChar(ri, exact_col) is not a room spot
					blocked = true; break
			else
				left = floor(exact_col); right = ceil(exact_col)
				if grid_baseChar(ri, left) is not a room spot
				   AND grid_baseChar(ri, right) is not a room spot
					blocked = true; break
		if blocked: continue to next (r, c)
		for each col ci strictly between pc and c
			exact_row = pr + (double)(ci - pc) * (r - pr) / (c - pc)
			if exact_row is exactly an integer
				if grid_baseChar(exact_row, ci) is not a room spot
					blocked = true; break
			else
				top = floor(exact_row); bottom = ceil(exact_row)
				if grid_baseChar(top, ci) is not a room spot
				   AND grid_baseChar(bottom, ci) is not a room spot
					blocked = true; break
		if not blocked
			visible[r * ncols + c] = true
	return visible

#### `grid_buildPlayerDisplay`:

	allocate result string of same dimensions as base, initialized to all spaces
	compute visible[] via grid_computeVisible(grid, pr, pc)
	for each gridpoint (r, c)
		if visible[r * ncols + c]
			knownMap[r * ncols + c] = grid_baseChar(r, c)   // learn this spot
			ch = grid_displayChar(r, c)                     // occupant or floor char
			if r == pr and c == pc: ch = '@'                // override with self symbol
			result[r * (ncols + 1) + c] = ch
		else if knownMap[r * ncols + c] != ' '
			result[r * (ncols + 1) + c] = knownMap[r * ncols + c]  // remembered boundary or floor
		else
			result[r * (ncols + 1) + c] = ' '
		insert '\n' at position (ncols) of each row
	free(visible)
	return result

#### `grid_buildSpectatorDisplay`:

	allocate result as a copy of grid->display
	return result

#### `grid_randomRoomSpot`:

	collect all (r, c) where grid_baseChar is '.' and grid_displayChar is '.'
	if list is empty: return false
	pick a random index into the list
	set *r and *c to that gridpoint
	return true

---

## Testing plan

### Unit testing

The `grid` module will be tested with a standalone program `grid_test.c`, compiled and run independently of the server or client. Tests will:

- Load each provided map file and assert `nrows`, `ncols`, and total character count match expected values.
- Call `grid_isRoomSpot`, `grid_isSpot`, and `grid_isOccupiable` on known coordinates from the example map and assert correct results.
- Call `grid_computeVisible` from positions used in the Requirements Spec visibility examples and compare results against the hand-drawn diagrams.
- Call `grid_randomRoomSpot` 1000 times and assert every returned point passes `grid_isRoomSpot`.
- Call `grid_buildPlayerDisplay` and assert `@` appears at the player's position, unseen spots are blank, and previously seen boundaries persist.
- Test edge cases: player at a corner, player at a passage entrance, player adjacent to a wall.

The server's `sanitizeName` function will be tested in isolation with over-length names, empty names, and strings containing special characters.

### Integration testing

**Server alone:** Using the provided `miniclient` tool with crafted input files to test:

- Valid and invalid `PLAY` messages: empty name, over-length name, special characters, game full.
- Valid and invalid `SPECTATE` messages, including spectator replacement.
- All eight movement keys and their uppercase sprint variants.
- Movement into walls, passage spots, gold piles, and other players.
- Correct `GOLD` message values (n, p, r) after each collection event.
- `KEY Q` from a player and from a spectator.
- Malformed and unknown message types, verifying the server does not crash.
- Full game-over scenario verifying the summary string format.

Run as `./server 2>server.log maps/main.txt` and inspect the log after each session.

**Client alone:** Tested against the provided reference server binary (`~/cs50-dev/shared/nuggets/linux/server`):

- Joining as spectator and verifying status line and full-grid display.
- Joining as player and verifying `@` symbol, correct status line, and display updates after moves.
- All eight movement keys and sprint variants.
- Deliberately resizing the terminal below minimum dimensions and verifying the resize prompt.
- Sending `Q` and verifying clean ncurses teardown and printed explanation.
- Receiving a malformed server message and verifying no crash and a status-line note.

### System testing

Client and server tested together on the Thayer cluster (e.g., server on `babylon5`, client on `plink`):

- Full game with two to four human players; verify all purses sum to exactly 250 at game over.
- Full game using the reference `bot` clients to stress-test movement, gold collection, and player swapping.
- Connecting 26 players simultaneously to test `MaxPlayers` enforcement and correct rejection of a 27th.
- Player quitting mid-game; verify symbol is removed and letter is never reused.
- Spectator replacement mid-game; verify the prior spectator receives the correct `QUIT` message.
- Running both programs under `valgrind --leak-check=full`; confirm no unexpected leaks (ncurses leaks are ignored per spec).
- Running `make clean && make all` from the top-level directory on `plink`; confirm zero compiler warnings with standard `CFLAGS`.

---

## Limitations

> Bulleted list of any limitations of your implementation.
> This section may not be relevant when you first write your Implementation Plan, but could be relevant after completing the implementation.
