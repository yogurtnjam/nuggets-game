#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>
#include "grid.h"


//GRID_LOAD
grid_t* grid_load(const char* mapfile) {

    FILE* fp;
    fp = fopen(mapfile, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: Loading Map File for Reading");
        return NULL;
    }

    //these do not include the \n character
    int nrows = 0;
    int ncols = 0;

    char buffer[500];

    //loop to count the cols and rows
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        int len = strlen(buffer) - 1; //minus 1 for the \n char
        if (len > ncols) ncols = len;
        nrows++;
    }

    //allocate baseMap
    char* baseMap = malloc((nrows * (ncols + 1)) + 1);

    rewind(fp);

    //loop through making the basemap
    int row = 0;
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0'; //strip the newline char

        //loop through each char
        for (int col = 0; col < ncols; col++) {
            baseMap[row * (ncols + 1) + col] = buffer[col];
        }
        baseMap[row * (ncols + 1) + ncols] = '\n';   //add back the new line char

        
        row++;
    }

    //null terminate the string
    baseMap[nrows * (ncols + 1)] = '\0';

    fclose(fp);

    //copy to knownMap
    char* knownMap = malloc((nrows * (ncols + 1)) + 1);

    //makes an empty knownMap
    memset(knownMap, ' ', (nrows * (ncols + 1)) + 1);
    for (int r = 0; r < nrows; r++) {
        knownMap[r * (ncols + 1) + ncols] = '\n';
    }
    knownMap[nrows * (ncols + 1)] = '\0';
        

    //make the grid
    grid_t* grid = malloc(sizeof(grid_t));
    if (grid == NULL) {
        perror("Error: Allocating Memory for Grid Struct\n");
    }

    grid->ncols = ncols;
    grid->nrows = nrows;
    grid->knownMap = knownMap;
    grid->baseMap = baseMap;

    return grid;
}

void grid_delete(grid_t* grid) {
    free(grid->baseMap);
    free(grid->knownMap);
    free(grid);
}

int grid_getRows(grid_t* grid) {
    return grid->nrows;
}

int grid_getCols(grid_t* grid) {
    return grid->ncols;
}

bool checkSpotHelper(grid_t* grid, int r, int c) {
    if (grid == NULL) {
        return false;
    }

    if (r < 0 || r >= grid->nrows ||
        c < 0 || c >= grid->ncols) {
        return false;
    }  

    return true;
}


char grid_baseChar(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return '\0';

    int index = r * (grid->ncols + 1) + c;

    return grid->baseMap[index];
}

//returns \0 for no char
//THIS ACCESSES THE KNOWN MAP
char grid_displayChar(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return '\0';

    int index = r * (grid->ncols + 1) + c;

    return grid->knownMap[index];
}

//could add checks for what kind of char is added
//THIS ACCESSES THE KNOWN MAP
void grid_setDisplay(grid_t* grid, int r, int c, char ch) {
    if (!checkSpotHelper(grid, r, c)) {
        fprintf(stderr, "Error: Invalid inputs into grid_setDisplay\n");
    }

    int index = r * (grid->ncols + 1) + c;

    grid->knownMap[index] = ch;
}


//spot must be .
bool grid_isRoomSpot(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return '\0';

    int index = r * (grid->ncols + 1) + c;

    if (grid->baseMap[index] == '.') return true;

    return false;
}

//either . or #
bool grid_isSpot(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return '\0';

    int index = r * (grid->ncols + 1) + c;

    char spot = grid->baseMap[index];

    if ((spot == '.') || (spot == '#')) {
        return true;
    }
    return false;
}

//checks for . # * or A-Z
bool grid_isOccupiable(grid_t* grid, int r, int c) {
    if (!checkSpotHelper(grid, r, c)) return '\0';

    int index = r * (grid->ncols + 1) + c;

    char spot = grid->baseMap[index];

    if ((spot == '.') || (spot == '#') || 
        (spot == '*') ||(spot >= 'A' && spot <= 'Z')) {
        return true;
    }

    return false;
}

typedef struct {
    int row;
    int col;
} coord_t;

bool grid_randomRoomSpot(grid_t* grid, int* r, int* c) {
    if (grid == NULL || r == NULL || c == NULL) return false;

    // max possible allocation
    coord_t* roomSpots = malloc(grid->nrows * grid->ncols * sizeof(coord_t)); 

    int numSpots = 0;
    //loop through every point
    for (int col = 0; col < grid->ncols; col++) {
        for (int row = 0; row < grid->nrows; row++) {
            int index = row * (grid->ncols + 1) + col; //accounts for the \n char at the end of the line

            if (grid->knownMap[index] == '.' && grid->baseMap[index] == '.') {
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

    //seed random number generation
    //should really only be seeding once not everytime in the function
    srand(time(NULL));

    int randSpot = rand() % numSpots;

    *r = roomSpots[randSpot].row;
    *c = roomSpots[randSpot].col;


    free(roomSpots);
    return true;
}

bool* grid_computeVisible(grid_t* grid, int pr, int pc) {
    if (grid == NULL) return NULL;

    //initalizes all things to false in this grid
    bool* visible = calloc(grid->ncols * grid->nrows, sizeof(bool));
    if (visible == NULL) {
        printf("Error: Allocating memory to compute visibility\n");
        return NULL;
    }

    //loop through the whole grid
    for (int row = 0; row < grid->nrows; row++) {
        for (int col = 0; col < grid->ncols; col++) {

            //compute current visibility index
            int visIndex = row * grid->ncols + col;

            //make sure players own cell is visible.
            if (row == pr && col == pc) {
                visible[visIndex] = true;
                continue;
            }

            bool blocked = false;

            // scan rows between the current point and the player 
            // skip if same row as player (division by zero)
            if (row != pr) {
                //which direction to move in (below means upward (-1), above means downward (+1))
                int rowStep = (row < pr) ? 1 : -1;

                //walk from the current point to the player moving one step
                //does not check the player's cell (since it is already seen)
                for (int anotherRow = row + rowStep; anotherRow != pr; anotherRow += rowStep) {

                    //calculates the equation of the line for the vision
                    double exact_col = pc + (double)(anotherRow - pr) * (col - pc) / (row - pr);

                    //if the vision line hits only one thing exactly
                    //if that coord is not a room spot then vision is blocked
                    if (exact_col == floor(exact_col)) {
                        if (!grid_isRoomSpot(grid, anotherRow, (int)exact_col)) {
                            blocked = true;
                            break;
                        }
                    } 
                    //line of vision is between two cells
                    //if they are both not room spots then vision is also blocked
                    else {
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

            //  Does the same thing as above but for the cols
            // scan cols between this point and the player 
            // skip if same col as player (division by zero)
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

//builds the player display
char* grid_buildPlayerDisplay(grid_t* grid, int pr, int pc, char playerLetter) {
    if (!checkSpotHelper(grid, pr, pc)) return '\0';

    //make copy of the map
    //does this need a null character?
    char* resultMap = malloc((grid->nrows * (grid->ncols + 1)) + 1);
    if (resultMap == NULL) {
        perror("Error: Failed to Allocate Memory to a Map\n");
    }
    strcpy(resultMap, grid->knownMap);

    //computer visible
    bool* visible = grid_computeVisible(grid, pr, pc);

    for (int c = 0; c < grid->ncols; c++) {
        for (int r = 0; r < grid->nrows; r++) {
            int mapIndex = r * (grid->ncols + 1) + c; //accounts for \n
            int visIndex = r * (grid->ncols) + c; //has no \n chars

            if (visible[visIndex]) {
                grid->knownMap[mapIndex] = grid->baseMap[mapIndex];
                char ch = grid_displayChar(grid, r, c);
                if (r == pr && c == pc) ch = playerLetter;
                resultMap[mapIndex] = ch;
            } 
            else if (grid->knownMap[mapIndex] != ' ') {
                //must be remembered boundary or floor
                resultMap[mapIndex] = grid->knownMap[mapIndex];
            } 
            else { //unkown coordinate
                resultMap[mapIndex] = ' ';
            }
        }
    }

    free(visible);

    return resultMap;
}


char* grid_buildSpectatorDisplay(grid_t* grid) {
    return grid->baseMap;
}
    