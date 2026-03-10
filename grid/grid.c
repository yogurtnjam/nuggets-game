#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include "grid.h"

const int VISION_RADIUS = 5;

/**************** grid_load ****************/
grid_t* grid_load(const char* mapfile) {

    FILE* fp = fopen(mapfile, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: Loading Map File for Reading\n");
        return NULL;
    }

    // these do not include the \n character
    int nrows = 0;
    int ncols = 0;

    char buffer[500];

    // loop to count the cols and rows
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        int len = strlen(buffer) - 1;  // minus 1 for the \n char
        if (len > ncols) ncols = len;
        nrows++;
    }

    // allocate baseMap
    char* baseMap = malloc((nrows * (ncols + 1)) + 1);
    if (baseMap == NULL) {
        fclose(fp);
        return NULL;
    }

    rewind(fp);

    // loop through making the basemap
    int row = 0;
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';  // strip the newline char

        // loop through each char — pad short rows with spaces
        for (int col = 0; col < ncols; col++) {
            if (col < (int)strlen(buffer)) {
                baseMap[row * (ncols + 1) + col] = buffer[col];
            } else {
                baseMap[row * (ncols + 1) + col] = ' ';
            }
        }
        baseMap[row * (ncols + 1) + ncols] = '\n';  // add back the newline char
        row++;
    }

    // null terminate the string
    baseMap[nrows * (ncols + 1)] = '\0';

    fclose(fp);

    // allocate knownMap — the live display layer (players, gold overlaid on terrain)
    // starts as all spaces; gets populated by grid_setDisplay
    char* knownMap = malloc((nrows * (ncols + 1)) + 1);
    if (knownMap == NULL) {
        free(baseMap);
        return NULL;
    }

    memset(knownMap, ' ', (nrows * (ncols + 1)) + 1);
    for (int r = 0; r < nrows; r++) {
        knownMap[r * (ncols + 1) + ncols] = '\n';
    }
    knownMap[nrows * (ncols + 1)] = '\0';

    // make the grid struct
    grid_t* grid = malloc(sizeof(grid_t));
    if (grid == NULL) {
        free(baseMap);
        free(knownMap);
        return NULL;
    }

    grid->ncols    = ncols;
    grid->nrows    = nrows;
    grid->knownMap = knownMap;
    grid->baseMap  = baseMap;

    return grid;
}

/**************** grid_delete ****************/
void grid_delete(grid_t* grid) {
    if (grid == NULL) return;
    free(grid->baseMap);
    free(grid->knownMap);
    free(grid);
}

/**************** grid_getRows ****************/
int grid_getRows(grid_t* grid) {
    return grid->nrows;
}

/**************** grid_getCols ****************/
int grid_getCols(grid_t* grid) {
    return grid->ncols;
}

/**************** checkSpotHelper ****************/
// Returns true if (r,c) is within grid bounds.
static bool checkSpotHelper(grid_t* grid, int r, int c) {
    if (grid == NULL) return false;
    if (r < 0 || r >= grid->nrows) return false;
    if (c < 0 || c >= grid->ncols) return false;
    return true;
}

/**************** grid_baseChar ****************/
char grid_baseChar(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return '\0';
    return grid->baseMap[r * (grid->ncols + 1) + c];
}

/**************** grid_displayChar ****************/
// Returns the current live display character (player, gold, or terrain).
char grid_displayChar(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return '\0';
    return grid->knownMap[r * (grid->ncols + 1) + c];
}

/**************** grid_setDisplay ****************/
// Sets a character in the live display layer.
void grid_setDisplay(grid_t* grid, int r, int c, char ch) {
    if (!checkSpotHelper(grid, r, c)) {
        fprintf(stderr, "Error: Invalid inputs into grid_setDisplay\n");
        return;
    }
    grid->knownMap[r * (grid->ncols + 1) + c] = ch;
}

/**************** grid_isRoomSpot ****************/
// Returns true if the base map has '.' at (r,c).
bool grid_isRoomSpot(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return false;
    return grid->baseMap[r * (grid->ncols + 1) + c] == '.';
}

/**************** grid_isSpot ****************/
// Returns true if the base map has '.' or '#' at (r,c).
bool grid_isSpot(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return false;
    char spot = grid->baseMap[r * (grid->ncols + 1) + c];
    return (spot == '.' || spot == '#');
}

/**************** grid_isOccupiable ****************/
// Returns true if the base map has '.', '#', '*', or 'A'-'Z' at (r,c).
bool grid_isOccupiable(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return false;
    char spot = grid->baseMap[r * (grid->ncols + 1) + c];
    return (spot == '.' || spot == '#' ||
            spot == '*' || (spot >= 'A' && spot <= 'Z'));
}

/**************** grid_randomRoomSpot ****************/
// Pick a random room spot ('.') from the base map.
// FIX: only checks baseMap, not knownMap, so it works before any player joins.
bool grid_randomRoomSpot(grid_t* grid, int* r, int* c) {
    if (grid == NULL || r == NULL || c == NULL) return false;

    typedef struct { int row; int col; } coord_t;

    coord_t* roomSpots = malloc(grid->nrows * grid->ncols * sizeof(coord_t));
    if (roomSpots == NULL) return false;

    int numSpots = 0;
    for (int row = 0; row < grid->nrows; row++) {
        for (int col = 0; col < grid->ncols; col++) {
            int index = row * (grid->ncols + 1) + col;
            if (grid->baseMap[index] == '.') {
                roomSpots[numSpots].row = row;
                roomSpots[numSpots].col = col;
                numSpots++;
            }
        }
    }

    if (numSpots == 0) {
        free(roomSpots);
        return false;
    }

    // NOTE: do NOT call srand() here — the server seeds rand() once in main()
    int randSpot = rand() % numSpots;
    *r = roomSpots[randSpot].row;
    *c = roomSpots[randSpot].col;

    free(roomSpots);
    return true;
}

/**************** grid_computeVisible ****************/
// Returns a malloc'd bool array [nrows * ncols] where visible[r*ncols+c] is
// true if (r,c) is visible from player position (pr, pc).
// Caller must free() the result.
bool* grid_computeVisible(grid_t* grid, int pr, int pc) {
    if (grid == NULL) return NULL;

    bool* visible = calloc(grid->ncols * grid->nrows, sizeof(bool));
    if (visible == NULL) {
        fprintf(stderr, "Error: Allocating memory to compute visibility\n");
        return NULL;
    }

    for (int row = 0; row < grid->nrows; row++) {
        for (int col = 0; col < grid->ncols; col++) {

            int visIndex = row * grid->ncols + col;

            // player's own cell is always visible
            if (row == pr && col == pc) {
                visible[visIndex] = true;
                continue;
            }

            // check the radius of the vision area 
            // if current spot is too far away then don't include
            int dr = row - pr;
            int dc = col - pc;
            if (dr*dr + dc*dc > VISION_RADIUS*VISION_RADIUS) {
                visible[visIndex] = false;
                continue;
            }

            bool blocked = false;

            // scan intermediate rows between (row,col) and (pr,pc)
            if (row != pr) {
                int rowStep = (row < pr) ? 1 : -1;

                for (int anotherRow = row + rowStep; anotherRow != pr; anotherRow += rowStep) {
                    double exact_col = pc + (double)(anotherRow - pr) * (col - pc) / (row - pr);

                    if (exact_col == floor(exact_col)) {
                        if (!grid_isRoomSpot(grid, anotherRow, (int)exact_col)) {
                            blocked = true;
                            break;
                        }
                    } else {
                        int left  = (int)floor(exact_col);
                        int right = (int)ceil(exact_col);
                        if (!grid_isRoomSpot(grid, anotherRow, left) &&
                            !grid_isRoomSpot(grid, anotherRow, right)) {
                            blocked = true;
                            break;
                        }
                    }
                }
            }

            // scan intermediate cols between (row,col) and (pr,pc)
            if (!blocked && col != pc) {
                int colStep = (col < pc) ? 1 : -1;

                for (int anotherCol = col + colStep; anotherCol != pc; anotherCol += colStep) {
                    double exact_row = pr + (double)(anotherCol - pc) * (row - pr) / (col - pc);

                    if (exact_row == floor(exact_row)) {
                        if (!grid_isRoomSpot(grid, (int)exact_row, anotherCol)) {
                            blocked = true;
                            break;
                        }
                    } else {
                        int top    = (int)floor(exact_row);
                        int bottom = (int)ceil(exact_row);
                        if (!grid_isRoomSpot(grid, top,    anotherCol) &&
                            !grid_isRoomSpot(grid, bottom, anotherCol)) {
                            blocked = true;
                            break;
                        }
                    }
                }
            }

            visible[visIndex] = !blocked;
        }
    }

    return visible;
}

/**************** grid_buildPlayerDisplay ****************/
// Build a personalized display string for one player.
//
// Parameters:
//   grid     — the game grid
//   pr, pc   — player's current row and column
//   knownMap — the player's personal memory of seen terrain (updated in place)
//   letter   — the player's assigned letter (shown as '@' at their own position)
//
// Returns a newly malloc'd string; caller must free().
//
// Design: knownMap is owned by the server (one per player_t). The grid's
// knownMap is the live display layer (players, gold). This function reads
// the live layer to get current occupants, and updates the caller's knownMap
// with newly-seen terrain so that previously-visited spots persist.
char* grid_buildPlayerDisplay(grid_t* grid, int pr, int pc,
                               char* knownMap, char letter)
{
    if (grid == NULL || knownMap == NULL) return NULL;
    if (!checkSpotHelper(grid, pr, pc)) return NULL;

    int nrows = grid->nrows;
    int ncols = grid->ncols;
    int len   = nrows * (ncols + 1) + 1;

    char* resultMap = malloc(len);
    if (resultMap == NULL) return NULL;

    bool* visible = grid_computeVisible(grid, pr, pc);
    if (visible == NULL) {
        free(resultMap);
        return NULL;
    }

    for (int r = 0; r < nrows; r++) {
        for (int c = 0; c < ncols; c++) {
            int mapIndex = r * (ncols + 1) + c;  // index with newlines
            int visIndex = r * ncols + c;         // index without newlines

            if (visible[visIndex]) {
                knownMap[mapIndex] = grid->baseMap[mapIndex];
                char live = grid->knownMap[mapIndex];
                char ch;
                if (r == pr && c == pc) {
                    ch = '@';
                } else if (live != ' ') {
                    ch = live;
                } else {
                    ch = grid->baseMap[mapIndex];
                }
                resultMap[mapIndex] = ch;

            } else if (knownMap[mapIndex] != ' ') {
                // previously seen — show remembered terrain, not current occupant
                resultMap[mapIndex] = knownMap[mapIndex];

            } else {
                // never seen — blank
                resultMap[mapIndex] = ' ';
            }
        }
        resultMap[r * (ncols + 1) + ncols] = '\n';
    }
    resultMap[len - 1] = '\0';

    free(visible);
    return resultMap;
}

/**************** grid_buildSpectatorDisplay ****************/
// Build a full display string showing the entire live map.
// Returns a newly malloc'd string; caller must free().
char* grid_buildSpectatorDisplay(grid_t* grid) {
    if (grid == NULL) return NULL;

    int nrows = grid->nrows;
    int ncols = grid->ncols;
    int len   = nrows * (ncols + 1) + 1;

    char* copy = malloc(len);
    if (copy == NULL) return NULL;

    memcpy(copy, grid->knownMap, len);
    return copy;
}
