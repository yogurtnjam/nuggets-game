#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "grid.h"

int main() {

    /******************** testing loading map ***********************/
    printf("\nLoading Map...\n");
    grid_t* grid = grid_load("../maps/main.txt");

    if (grid == NULL) {
        fprintf(stderr, "Error: Grid was NULL\n");
        return 1;
    }

    int rows = grid_getRows(grid);
    int cols = grid_getCols(grid);

    //Check each part of the grid
    printf("Num Rows: %d\n", rows);
    printf("Num Cols: %d\n", cols);

    /******************** print whole map ***********************/
    printf("\nPrinting out Map\n");

    printf("%s", grid_buildSpectatorDisplay(grid));

    /******************** check char access ***********************/
    //These are selected chars for the main.txt file
    printf("\nTesting Character Access...\n");

    //First check invalid input for all known and base maps
    printf("Testing invalid inputs (none should throw error)\n");
    
    //NULL grid
    char ch = grid_baseChar(NULL, rows - 2, cols - 2);
    ch = grid_displayChar(NULL, rows - 2, cols - 2);

    //Invlaid row
    ch = grid_baseChar(grid, rows + 2, cols - 2);
    ch = grid_baseChar(grid, -3, cols - 2);
    ch = grid_displayChar(grid, rows + 2, cols - 2);
    ch = grid_displayChar(grid, -3, cols - 2);

    //Invalid cols
    ch = grid_baseChar(grid, rows - 2, cols + 2);
    ch = grid_baseChar(grid, rows - 2, -3);
    ch = grid_displayChar(grid, rows - 2, cols + 2);
    ch = grid_displayChar(grid, rows - 2, -3);

    //*** these checks only work for the main.txt map ***
    //First check the base map
/******************** check char access ***********************/
    printf("\nTesting Character Access...\n");

    // named coordinates for main.txt
    int emptyR  = 0,  emptyC  = 0;   // ' '
    int cornerR = 0,  cornerC = 2;   // '+'
    int wallHR  = 0,  wallHC  = 3;   // '-'
    int wallVR  = 1,  wallVC  = 2;   // '|'
    int roomR   = 2,  roomC   = 7;   // '.'
    int corrR   = 2,  corrC   = 13;  // '#'

    ch = grid_baseChar(grid, emptyR,  emptyC);
    printf("Should be empty space ( ): '%c'\n", ch);

    ch = grid_baseChar(grid, cornerR, cornerC);
    printf("Should be corner (+):      '%c'\n", ch);

    ch = grid_baseChar(grid, wallHR,  wallHC);
    printf("Should be wall (-):        '%c'\n", ch);

    ch = grid_baseChar(grid, wallVR,  wallVC);
    printf("Should be wall (|):        '%c'\n", ch);

    ch = grid_baseChar(grid, roomR,   roomC);
    printf("Should be room spot (.):   '%c'\n", ch);

    ch = grid_baseChar(grid, corrR,   corrC);
    printf("Should be corridor (#):    '%c'\n", ch);


    /******************** check spot classification ***********************/
    printf("\nTesting Spot Classification...\n");

    // grid_isRoomSpot — only '.' returns true
    printf("isRoomSpot '.' → should be true:  %s\n", grid_isRoomSpot(grid, roomR,   roomC)   ? "true" : "false");
    printf("isRoomSpot '#' → should be false: %s\n", grid_isRoomSpot(grid, corrR,   corrC)   ? "true" : "false");
    printf("isRoomSpot '+' → should be false: %s\n", grid_isRoomSpot(grid, cornerR, cornerC) ? "true" : "false");
    printf("isRoomSpot ' ' → should be false: %s\n", grid_isRoomSpot(grid, emptyR,  emptyC)  ? "true" : "false");

    // grid_isSpot — '.' or '#' returns true
    printf("\nisSpot '.' → should be true:  %s\n", grid_isSpot(grid, roomR,   roomC)   ? "true" : "false");
    printf("isSpot '#' → should be true:  %s\n", grid_isSpot(grid, corrR,   corrC)   ? "true" : "false");
    printf("isSpot '+' → should be false: %s\n", grid_isSpot(grid, cornerR, cornerC) ? "true" : "false");
    printf("isSpot ' ' → should be false: %s\n", grid_isSpot(grid, emptyR,  emptyC)  ? "true" : "false");

    // grid_isOccupiable — '.', '#', '*', or A-Z returns true
    printf("\nisOccupiable '.' → should be true:  %s\n", grid_isOccupiable(grid, roomR,   roomC)   ? "true" : "false");
    printf("isOccupiable '#' → should be true:  %s\n", grid_isOccupiable(grid, corrR,   corrC)   ? "true" : "false");
    printf("isOccupiable '+' → should be false: %s\n", grid_isOccupiable(grid, cornerR, cornerC) ? "true" : "false");
    printf("isOccupiable ' ' → should be false: %s\n", grid_isOccupiable(grid, emptyR,  emptyC)  ? "true" : "false");

    // manually place a player letter and recheck
    grid_setDisplay(grid, roomR, roomC, 'A');
    printf("isOccupiable 'A' → should be true:  %s\n", grid_isOccupiable(grid, roomR, roomC) ? "true" : "false");
    grid_setDisplay(grid, roomR, roomC, '.');  // restore


    /******************** testing random spot ***********************/
    printf("\nTesting grid_randomRoomSpot...\n");

    // invalid inputs
    printf("Testing invalid inputs (none should throw error)\n");

    int randR = -1, randC = -1;

    // NULL guards
    grid_randomRoomSpot(NULL, &randR, &randC);
    grid_randomRoomSpot(grid, NULL,   &randC);
    grid_randomRoomSpot(grid, &randR, NULL);

    // valid inputs
    printf("\nTesting Valid Inputs\n");

    bool found = grid_randomRoomSpot(grid, &randR, &randC);

    printf("Random grid spot succcess? %s\n", found ? "true" : "false");
    printf("Row in bounds? %s\n", (randR >= 0 && randR < rows) ? "true" : "false");
    printf("Col in bounds? %s\n", (randC >= 0 && randC < cols) ? "true" : "false");
    printf("isRoomSpot '.' ? %s\n", grid_isRoomSpot(grid, randR, randC) ? "true" : "false");

    /******************** testing player display ***********************/

    printf("\nTesting player display...\n");

    int pr = 1, pc = 3; //will put player in a room

    char* display = grid_buildPlayerDisplay(grid, pr, pc, grid->knownMap, 'A');
    printf("%s", display);
    free(display);

    /******************** testing visibility ***********************/

/*
    printf("Moving to the left one step\n");
    display = grid_buildPlayerDisplay(grid, 16, 35, grid->knownMap, 'A');
    printf("%s", display);
    free(display);

    */

    
    printf("Moving to the left one step\n");
    display = grid_buildPlayerDisplay(grid, 16, 41, grid->knownMap,'A');
    printf("%s", display);
    free(display);

    printf("Moving to the left one step\n");
    display = grid_buildPlayerDisplay(grid, 16, 40, grid->knownMap, 'A');
    printf("%s", display);
    free(display);

    printf("Moving to the left one step\n");
    display = grid_buildPlayerDisplay(grid, 16, 39, grid->knownMap, 'A');
    printf("%s", display);
    free(display);

    printf("Moving to the left one step\n");
    display = grid_buildPlayerDisplay(grid, 16, 38, grid->knownMap, 'A');
    printf("%s", display);
    free(display);
    

    /******************** delete grid ***********************/

    printf("\nDeleting the grid...\n");

    grid_delete(grid);
    return 0;
}

