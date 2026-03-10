# server

The server program implements all game logic for the Nuggets game.
It loads a map, manages connected players and spectators, processes
movement and gold collection, and broadcasts updated displays to all
clients over UDP.

## Contents

| File | Description |
|------|-------------|
| `server.c` | Full server implementation |
| `Makefile` | Builds the `server` binary |
| `testing.sh` | Integration test script |
| `.gitignore` | Excludes compiled binary, object files, and logs |

## Usage

```bash
./server map.txt [seed]
```

- `map.txt` — path to a valid map file (required)
- `seed` — optional positive integer seed for the random number generator; if omitted, `getpid()` is used

The server prints its port number to stdout on startup. All diagnostic
output is logged to stderr:

```bash
./server maps/main.txt 2>server.log
./server maps/main.txt 42 2>server.log
```

## Compiling

```bash
make
```

Requires `../grid/grid.a` and `../support/support.a` to be built first,
or build from the top-level directory with `make all`.

To clean:

```bash
make clean
```

## Design

The server maintains all game state in a single global `game_t` struct.
Each connected player is stored as a `player_t` struct containing their
position, purse, network address, assigned letter, and a `knownMap`
string recording every gridpoint they have ever seen.

Incoming messages are routed by `handleMessage`:

| Message | Handler | Description |
|---------|---------|-------------|
| `PLAY <name>` | `handlePlay` | Add a new player |
| `SPECTATE` | `handleSpectate` | Add or replace spectator |
| `KEY <k>` | `handleKey` | Process keystroke |

After every move, `updateAllClients` rebuilds and sends a personalized
`DISPLAY` message to every active player and the spectator.

## Testing

Run the integration tests (requires `miniclient` in `../support/` and a map at `../maps/main.txt`):

```bash
bash testing.sh
```

The script covers:

- Argument validation (missing map, bad seed, too many args)
- `PLAY` with valid and invalid names
- `SPECTATE` and spectator replacement
- Unknown message types
- All 8 movement keys and sprint
- `KEY Q` from player and spectator
- Server robustness against malformed messages