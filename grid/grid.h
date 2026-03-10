#ifndef GRID_H
#define GRID_H

#include <stdbool.h>

typedef struct {
    char* baseMap;
    char* knownMap;
    int nrows;
    int ncols;
} grid_t;


/**************** grid_load ****************/
/* Load map file and return initialized grid.
 * Returns NULL on error.
 */
grid_t* grid_load(const char* mapfile);


/**************** grid_delete ****************/
/* Free all memory associated with a grid. */
void grid_delete(grid_t* grid);


/**************** grid dimensions ****************/
/* Return number of rows in grid. */
int grid_getRows(grid_t* grid);

/* Return number of columns in grid. */
int grid_getCols(grid_t* grid);


/**************** character access ****************/
/* Return character from base map at (r, c). */
char grid_baseChar(grid_t* grid, int r, int c);

/* Return character from live display at (r, c). */
char grid_displayChar(grid_t* grid, int r, int c);


/**************** character setting ****************/
/* Set live display character at (r, c) to ch. */
void grid_setDisplay(grid_t* grid, int r, int c, char ch);


/**************** classification ****************/
/* Return true if (r, c) is a room spot ('.'). */
bool grid_isRoomSpot(grid_t* grid, int r, int c);

/* Return true if (r, c) is a floor spot ('.' or '#'). */
bool grid_isSpot(grid_t* grid, int r, int c);

/* Return true if (r, c) is occupiable by a player. */
bool grid_isOccupiable(grid_t* grid, int r, int c);


/**************** random placement ****************/
/* Pick a random empty room spot.
 * Sets *r and *c on success.
 * Returns false if no such spot exists.
 */
bool grid_randomRoomSpot(grid_t* grid, int* r, int* c);


/**************** visibility ****************/
/* Compute visibility from (pr, pc).
 * Returns heap-allocated bool array of size nrows*ncols.
 * Caller must free.
 */
bool* grid_computeVisible(grid_t* grid, int pr, int pc);


/**************** display building ****************/
/* Build display string for a player.
 * Updates knownMap in place.
 * Returns newly allocated string; caller must free.
 */
char* grid_buildPlayerDisplay(grid_t* grid,
                               int pr, int pc,
                               char* knownMap, 
                               char playerLetter);

/* Build display string for spectator.
 * Returns newly allocated string; caller must free.
 */
char* grid_buildSpectatorDisplay(grid_t* grid);


#endif // GRID_H