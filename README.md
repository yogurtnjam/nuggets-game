# Nuggets

This repository contains the code for the CS50 "Nuggets" game, in which players explore a set of rooms and passageways in search of gold nuggets.
The rooms and passages are defined by a *map* loaded by the server at the start of the game.
The gold nuggets are randomly distributed in *piles* within the rooms.
Up to 26 players, and one spectator, may play a given game.
Each player is randomly dropped into a room when joining the game.
Players move about, collecting nuggets when they move onto a pile.
When all gold nuggets are collected, the game ends and a summary is printed.

## Materials provided

See the [support library](support/README.md) for some useful modules.

See the [maps](maps/README.md) for some draft maps.

## Team

**Team 2, CS50, Winter 2026**

- Kenna — grid module
- Youmi — server (networking, message routing, player/spectator join)
- Max — server (game logic, movement, gold, game over)
- Aikins — client

## Directories

| Directory | Description |
|-----------|-------------|
| `support/` | Provided library: `message` module (UDP networking) and `log` module. Do not modify. |
| `maps/` | Map files for the game, including the team-designed custom map. |
| `grid/` | Grid module: loads the map, computes visibility, builds display strings for players and spectator. |
| `server/` | Server program: all game logic, player and spectator management, display broadcasting. |
| `client/` | Client program: ncurses terminal display, keystroke forwarding. |

## Building

To build all programs from the top-level directory:

```bash
make all
```

To clean all derived files:

```bash
make clean
```

## Running

Start the server:

```bash
./server/server maps/main.txt [seed] 2>server.log
```

Start a client as a player:

```bash
./client/client hostname port playername
```

Start a client as a spectator:

```bash
./client/client hostname port
```


## Extra Credit

### Vision Radius

The vision of the player is limited to a 5x5 radius. The constant of 5 for the radius is defined in the `grid.c` file.