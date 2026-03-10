# Client

The `client` program allows a human to join a Nuggets game server as either an interactive **player** or a view-only **spectator**.

## Usage

```bash
./client hostname port [playername]
```

| Argument | Description |
|---|---|
| `hostname` | Hostname or IP address of the server |
| `port` | Port number on which the server is listening |
| `playername` | (Optional) Name to join as a player; omit to join as a spectator |

## Compiling

```bash
make
```

This builds `client` against the `support` library and links `ncurses`.

## Description

The client connects to a running Nuggets server via UDP and handles all display and input for the user.

**Player mode** (`playername` provided):
- Sends `PLAY <playername>` to the server and receives a letter ID.
- Reads keystrokes and forwards them to the server as `KEY <c>` messages.
- Status line shows: player letter, gold in purse, gold remaining, and any gold just collected.

**Spectator mode** (no `playername`):
- Sends `SPECTATE` to the server.
- Displays the full game grid in real time but has no input control.
- Status line shows: gold remaining.

### Server messages handled

| Message | Action |
|---|---|
| `OK <id>` | Records the player's assigned letter |
| `GRID nrows ncols` | Stores grid dimensions; prompts user to resize terminal if too small |
| `GOLD n p r` | Updates gold-just-found, purse total, and gold remaining; refreshes status line |
| `DISPLAY\n<map>` | Renders the map grid starting on row 1 of the terminal |
| `QUIT <explanation>` | Tears down ncurses, prints the explanation, and exits |
| `ERROR <explanation>` | Displays the error message on the status line |

## Display

The client uses `ncurses` for full-screen rendering:
- **Row 0**: status line (gold counts, player ID).
- **Rows 1+**: the game map as received from the server.

If the terminal is too small for the grid, the client prompts the user to resize before continuing.

## Error Handling

- Wrong number of arguments → usage message to `stderr`, exit 1.
- Message module init failure → error to `stderr`, exit 2.
- Invalid hostname/port → error to `stderr`, exit 3.

## Testing

```bash
make test
```

Runs `testing.sh`, which exercises argument validation (too few, too many, bad port, unknown host) and various player/spectator join scenarios. Output is saved to `testing.out`.

## Dependencies

- `../support/message.h` — UDP message sending/receiving
- `../support/log.h` — logging
- `ncurses` — terminal display
