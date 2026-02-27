# CS50 Nuggets
## Design Spec
### Team 2, Winter, 2026

According to the [Requirements Spec](REQUIREMENTS.md), the Nuggets game requires two standalone programs: a client and a server.
Our design also includes a `grid` module.
We describe each program and module separately.
We do not describe the `support` library nor the modules that enable features that go beyond the spec.
We avoid repeating information that is provided in the requirements spec.

## Player

The *client* acts in one of two modes:

1. *spectator*, the passive spectator mode described in the requirements spec.
2. *player*, the interactive game-playing mode described in the requirements spec.

### User interface

See the requirements spec for both the command-line and interactive UI.

The client is run as:

	./client hostname port [playername]

If `playername` is provided the client joins as a player; if omitted it joins as a spectator.

### Inputs and outputs

**Input:** the client reads single-character keystrokes from the user and forwards them to the server as `KEY` messages. It also receives UDP messages from the server: `OK`, `GRID`, `GOLD`, `DISPLAY`, `QUIT`, and `ERROR`.

**Output:** the client renders the game grid to a full-screen ncurses display. Row zero is a status line; the remaining rows show the map. The player's status line shows their letter, purse size, and remaining gold; the spectator's shows only remaining gold. Transient messages (e.g. `GOLD received: 39`, `unknown keystroke`) appear briefly on the right side of the status line. After the game ends, the client prints the server's explanation to stdout. Diagnostic information is logged to stderr.

### Functional decomposition into modules

- `handleMessage`, which dispatches each incoming server message to the appropriate handler;
- `handleInput`, which reads one keystroke from stdin and sends it to the server;
- `refreshStatus`, which redraws the top status line with current game information.

### Pseudo code for logic/algorithmic flow

The client will run as follows:

	execute from the command line per the requirements spec
	parse the command line, validate parameters
	initialize ncurses display
	resolve hostname and port into a server address
	if playername provided: send "PLAY <playername>"
	else:                   send "SPECTATE"
	call message_loop(), passing handleMessage and handleInput
	call endwin() to clean up ncurses
	exit 0

#### handleMessage

	given a message from the server:
	if "OK <L>":       store player letter L
	if "GRID <nr> <nc>": store dimensions; verify window is large enough, wait if not
	if "GOLD <n> <p> <r>": update purse and remaining gold; if n > 0 set transient status message
	if "DISPLAY\n...": render each character to the ncurses window; call refreshStatus; refresh
	if "QUIT ...":     call endwin; print explanation to stdout; return true to stop loop
	if "ERROR ...":    store explanation as transient status message; call refreshStatus
	else:              set transient status message to "malformed message from server"
	return false

#### handleInput

	read one character from stdin via getch()
	if EOF or 'Q': send "KEY Q" to server; return true to stop loop
	else:          send "KEY <ch>" to server; return false

#### refreshStatus

	move cursor to row 0, column 0; clear the line
	if player: print "Player <L> has <purse> nuggets (<remaining> nuggets unclaimed)."
	if spectator: print "Spectator: <remaining> nuggets unclaimed."
	if transient message is set: print it on the right side of the status line; clear it
	call refresh()

### Major data structures

The client holds all its state in a single `clientState` structure containing: the server address, the player's assigned letter (null if spectator), a boolean indicating player vs. spectator mode, the grid dimensions received from the server, the player's current purse and the remaining gold count, and a short string buffer for transient status messages.

---

## Server

### User interface

See the requirements spec for the command-line interface.
There is no interaction with the user.

The server is run as:

	./server map.txt [seed]

### Inputs and outputs

**Input:** the server reads a map file at startup. It then receives UDP messages from clients: `PLAY`, `SPECTATE`, and `KEY`.

**Output:** the server sends `OK`, `GRID`, `GOLD`, `DISPLAY`, `QUIT`, and `ERROR` messages to clients over UDP. When the game ends it prints a game-over summary table to stdout. All other diagnostic information is logged to stderr.

### Functional decomposition into modules

- `initializeGold`, which distributes gold piles randomly across the map at startup;
- `handleMessage`, which dispatches each incoming client message to the appropriate handler;
- `handlePlay`, which admits a new player and sends initial game state;
- `handleSpectate`, which admits a new spectator, evicting any existing one;
- `handleKey`, which processes a player or spectator keystroke;
- `doMove`, which attempts one step of player movement;
- `updateAllClients`, which sends a fresh display to every connected client;
- `gameOver`, which broadcasts the final summary and exits.

### Pseudo code for logic/algorithmic flow

The server will run as follows:

	execute from the command line per the requirements spec
	parse the command line, validate parameters
	if seed provided: srand(seed); else srand(getpid())
	call grid_load() to read the map file; exit non-zero on failure
	initialize game state: numPlayers=0, goldRemaining=GoldTotal, hasSpectator=false
	call initializeGold()
	initialize the 'message' module
	print the port number on stderr
	call message_loop(), to await clients
	call gameOver() to inform all clients the game has ended
	clean up

#### initializeGold

	pick numPiles randomly in [GoldMinNumPiles, GoldMaxNumPiles]
	distribute GoldTotal nuggets across numPiles piles, each pile >= 1 nugget
	for each pile:
		pick a random empty room spot via grid_randomRoomSpot()
		place '*' at that spot in the display layer
		record the pile's location and nugget count

#### handleMessage

	if message starts with "PLAY ":    call handlePlay(from, name)
	if message equals "SPECTATE":      call handleSpectate(from)
	if message starts with "KEY ":     call handleKey(from, key)
	else: log the malformed message; send ERROR to sender
	return false

#### handlePlay

	if numPlayers >= MaxPlayers: send QUIT "Game is full"; return
	sanitize name: truncate to MaxNameLength, replace non-graphic/non-blank chars with '_'
	if name is empty: send QUIT "must provide player's name"; return
	allocate a new player; assign letter 'A' + numPlayers
	pick a random empty room spot for starting position
	set purse=0, active=true; allocate knownMap (all spaces)
	store player in game.players[numPlayers++]
	send OK, GRID, GOLD, DISPLAY to the new player

#### handleSpectate

	if hasSpectator: send QUIT to existing spectator
	store new spectator address; set hasSpectator=true
	send GRID, GOLD, full DISPLAY to the new spectator

#### handleKey

	resolve sender address to a player or spectator
	if spectator:
		if key == 'Q': send QUIT "Thanks for watching!"; clear spectator
		else: send ERROR "spectators can only press Q"
		return
	if player not found or not active: return
	if key == 'Q':
		set player active=false; remove player symbol from display
		send QUIT "Thanks for playing!"; call updateAllClients(); return
	compute direction delta (dr, dc) from key
	if key is uppercase (sprint): call doMove repeatedly until it returns false
	else: call doMove once
	if goldRemaining == 0: call gameOver()
	else: call updateAllClients()

#### doMove

	compute target position: nr = row + dr, nc = col + dc
	if target is not occupiable: return false
	if target holds gold ('*'):
		add pile's nuggets to player purse; subtract from goldRemaining
		remove pile from display; send GOLD to all clients
	if target holds another player (letter A-Z):
		find that player; swap their position with the moving player in the display
	update display: restore old cell to base character; set new cell to player letter
	update player's stored row and col
	return true

#### updateAllClients

	for each active player p:
		build display string via grid_buildPlayerDisplay(p.row, p.col, p.knownMap, p.letter)
		send DISPLAY to p
	if hasSpectator:
		build display string via grid_buildSpectatorDisplay()
		send DISPLAY to spectator

#### gameOver

	build summary string: "GAME OVER:\n" followed by one row per player (letter, purse, name)
	send QUIT with summary to all active players and to spectator
	print summary to stdout
	free all players and the grid
	exit 0

### Major data structures

The server's primary state is held in a single global `game` structure containing: a pointer to the `grid_t`, an array of `player_t` pointers indexed by letter offset, a count of players joined, the spectator's network address and a boolean indicating whether one is connected, the count of gold remaining, and an array recording the nugget count of each gold pile.

Each `player_t` holds: the player's assigned letter, sanitized name, network address, current row and column, purse total, an active flag, and a `knownMap` string the same size as the grid that accumulates every gridpoint the player has ever seen.

---

## Grid module

### Functional decomposition

- `grid_load` — reads a map file and returns a new `grid_t`; infers `nrows` and `ncols` from the file.
- `grid_delete` — frees all memory associated with a `grid_t`.
- `grid_getRows`, `grid_getCols` — return the row and column count of the grid.
- `grid_baseChar`, `grid_displayChar` — return the character at a given position from the base or display layer.
- `grid_setDisplay` — sets a character in the display layer at a given position.
- `grid_isRoomSpot` — returns true if the position is a room spot (`.`).
- `grid_isSpot` — returns true if the position is a room spot or passage spot.
- `grid_isOccupiable` — returns true if a player could legally move onto the position.
- `grid_randomRoomSpot` — picks a random room spot that is currently empty in the display layer.
- `grid_computeVisible` — computes the set of gridpoints visible from a given position using the line-of-sight algorithm in the requirements spec.
- `grid_buildPlayerDisplay` — constructs the display string for a specific player, combining their `knownMap` and current visibility.
- `grid_buildSpectatorDisplay` — returns a copy of the full live display string.

### Pseudo code for logic/algorithmic flow

#### grid_computeVisible

	allocate boolean array visible[nrows * ncols], initialized to false
	for each gridpoint (r, c) in the grid:
		blocked = false
		for each row ri strictly between pr and r:
			compute the exact column where the line segment crosses row ri
			if that column is exactly an integer:
				if grid_baseChar(ri, col) is not a room spot: blocked = true; break
			else:
				if BOTH floor(col) and ceil(col) are not room spots: blocked = true; break
		if not blocked:
			for each col ci strictly between pc and c (analogous check by column):
				...
		if not blocked: visible[r * ncols + c] = true
	return visible

#### grid_buildPlayerDisplay

	allocate display string of same dimensions as base, initialized to spaces
	compute visible[] via grid_computeVisible(pr, pc)
	for each gridpoint (r, c):
		if visible:
			update knownMap[r*ncols+c] to the base character at (r, c)
			set display character to the current display layer character
			if (r, c) is the player's own position: set character to '@'
		else if knownMap[r*ncols+c] is not a space:
			set display character to knownMap[r*ncols+c]
		else:
			set display character to ' '
	insert newlines after each row
	free visible; return display string

### Major data structures

The `grid_t` structure holds two flat character arrays each of length `nrows * ncols + nrows` (to include a newline after every row): `base`, which is loaded from the map file and never modified, and `display`, which is updated as players move and gold is collected. It also stores `nrows` and `ncols` as integers.
