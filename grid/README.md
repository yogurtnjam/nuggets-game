# Grid Module

### Kenna Schneider

## Testing

- To compile the `grid.c` file and the `testing.c` file run the command: `make`.
- To testing the grid module with the `testing.c` file run the command: `make test`. The output (stdout and stderr) will be piped inot the file `testing.out`.
- To test memory leaks with valgrind run the command: `make valgrind`. This will run the `testing.c` file with the valgrind flag. The output of stderr is pieped to stdout, but the output of stdout is piped to dev/null for easier readiblity of the valgrind messages.
- To clean folder of all testing files and compiled objects run the command: `make clean`.


## Changed from Impementation and Design Specs

#### grid_buildPlayerDisplay() Change

One change was made from the original `grid.h` file. This function:

```c
char* grid_buildPlayerDisplay(grid_t* grid, int pr, int pc, char* knownMap, char playerLetter);
```
was changed to..

```c
char* grid_buildPlayerDisplay(grid_t* grid, int pr, int pc, char playerLetter);
```

This was cahnged because the `knownMap` can be accessed from `grid_t*` pointer, and requiring other modules to look into `grid_t*` would be incorrect. 

#### grid_computeVisible() Change

The psuedo code written in the implementation spec did not work properly so the code was modified.