/*
 * grid.h — interface for the Nuggets grid module
 *
 * The grid module loads a map file and provides all spatial operations
 * needed by the server: character access, room/passage classification,
 * random placement, visibility computation, and display building.
 *
 * The grid maintains two internal character arrays:
 *   baseMap  — the original static map, never modified after load
 *   knownMap — the live display layer; updated by grid_setDisplay to
 *              reflect current positions of players and gold piles
 *
 * Team 2, CS 50 26W
 */

#ifndef GRID_H
#define GRID_H

#include <stdbool.h>

/**************** grid_t ****************/
typedef struct {
    char* baseMap;   // original map, never modified
    char* knownMap;  // live display layer (players, gold overlaid on terrain)
    int   nrows;
    int   ncols;
} grid_t;

/**************** grid_load ****************/
/*
 * Load a map file and return a new grid_t.
 * Returns NULL on any error.
 */
grid_t* grid_load(const char* mapfile);

/**************** grid_delete ****************/
/*
 * Free all memory associated with a grid.
 */
void grid_delete(grid_t* grid);

/**************** grid_getRows / grid_getCols ****************/
int grid_getRows(grid_t* grid);
int grid_getCols(grid_t* grid);

/**************** grid_baseChar ****************/
/*
 * Return the static base map character at (r, c).
 * Returns '\0' if out of bounds.
 */
char grid_baseChar(grid_t* grid, int r, int c);

/**************** grid_displayChar ****************/
/*
 * Return the current live display character at (r, c).
 * Returns '\0' if out of bounds.
 */
char grid_displayChar(grid_t* grid, int r, int c);

/**************** grid_setDisplay ****************/
/*
 * Set the live display character at (r, c) to ch.
 * Used by the server to place/move players and gold.
 */
void grid_setDisplay(grid_t* grid, int r, int c, char ch);

/**************** grid_isRoomSpot ****************/
/*
 * Return true if the base map has '.' at (r, c).
 */
bool grid_isRoomSpot(grid_t* grid, int r, int c);

/**************** grid_isSpot ****************/
/*
 * Return true if the base map has '.' or '#' at (r, c).
 */
bool grid_isSpot(grid_t* grid, int r, int c);

/**************** grid_isOccupiable ****************/
/*
 * Return true if the base map has '.', '#', '*', or 'A'-'Z' at (r, c).
 */
bool grid_isOccupiable(grid_t* grid, int r, int c);

/**************** grid_randomRoomSpot ****************/
/*
 * Choose a random '.' spot from the base map and write its coordinates
 * into *r and *c. Returns true on success, false if no room spots exist.
 * The caller must have already seeded rand().
 */
bool grid_randomRoomSpot(grid_t* grid, int* r, int* c);

/**************** grid_computeVisible ****************/
/*
 * Compute visibility from player position (pr, pc).
 * Returns a malloc'd bool array of size nrows*ncols where
 * result[r*ncols + c] is true if (r,c) is visible.
 * Caller must free() the result.
 */
bool* grid_computeVisible(grid_t* grid, int pr, int pc);

/**************** grid_buildPlayerDisplay ****************/
/*
 * Build a personalized display string for one player.
 *
 *   grid     — the game grid
 *   pr, pc   — player's current position
 *   knownMap — the player's personal terrain memory (updated in place)
 *              Must be nrows*(ncols+1)+1 bytes, same layout as baseMap.
 *   letter   — the player's letter; shown as '@' at their own position
 *
 * Currently visible spots are written to knownMap as base terrain so
 * that previously-seen rooms persist when the player moves away.
 *
 * Returns a newly malloc'd string; caller must free().
 */
char* grid_buildPlayerDisplay(grid_t* grid, int pr, int pc,
                               char* knownMap, char letter);

/**************** grid_buildSpectatorDisplay ****************/
/*
 * Build a full display string from the live display layer.
 * Shows all players, gold, and terrain.
 * Returns a newly malloc'd string; caller must free().
 */
char* grid_buildSpectatorDisplay(grid_t* grid);

#endif // GRID_H
