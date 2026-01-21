/*
Name: Cole Kelley
Email: Cwkelley1@crimson.ua.edu
Course Section: CS 481 
Homework #: 1
Instructions to compile the program: gcc -Wall -O3 -o lifeOptimized optimizedCSolution.c 
Instructions to run the program: ./lifeOptimized 1000 1000 1000 33 
(arguments: rows, cols, generations, starting percentage (percentage of cells set to true at first iteration))
(To Debug, run with the flag -DDEBUG)

This is the optimized solution.
*/

#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <stdbool.h>
#include <time.h>

double gettime(void) {
  struct timeval tval;
  gettimeofday(&tval, NULL);
  return ((double)tval.tv_sec + (double)tval.tv_usec / 1000000.0);
}

// Initialize everything to false
// Allocates memory for 2D array
bool **Alloc2DBoolArray(int rows, int cols) {
  bool **array = malloc(rows * sizeof(bool *));
  if (!array) return NULL;

  bool *data = calloc(rows * cols, sizeof(bool));
  if (!data) {
    free(array);
    return NULL;
  }

  for (int i = 0; i < rows; i++)
    array[i] = data + i * cols;
  

  return array;
}

// Fills the inner grid with random values based on user defined distribution
// ghost cells remain false.
void Fill2DArrayWithRandomValues(bool **array2D, int rows, int cols, int percent) {
  if (percent < 0 || percent > 100) {
    printf("Error! Percent should be between 0 and 100.\nValue: %d\n", percent);
    return;
  }

  for (int i = 1; i < rows - 1; i++) {
    for (int j = 1; j < cols - 1; j++) {
      array2D[i][j] = (rand() % 100 < percent);
    }
  }
}

void Free2DArray(bool **array) {
  if (!array) return;
  free(array[0]);
  free(array);
}

void print_grid(bool** grid, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            printf("%d ", grid[i][j] ? 1 : 0);
        }
        printf("\n");
    }
    printf("\n");
}

// Evaluates the next state, storing in resultGrid.
// Returns true if any cell changed state.
bool EvaluateState(bool **evalGrid, bool **resultGrid, int rows, int cols) {
  bool stateChanged = false;

  for (int i = 1; i < rows - 1; i++) {
    for (int j = 1; j < cols - 1; j++) {
      // Unrolled sum of neighbors (no branches needed since bool is 0/1) -- This was the main optimization introduced by the LLM. The previous iteration involved more complex funciotn calls.s
      int sum = evalGrid[i - 1][j - 1] + evalGrid[i - 1][j] + evalGrid[i - 1][j + 1] +
                evalGrid[i]    [j - 1] +                       evalGrid[i]    [j + 1] +
                evalGrid[i + 1][j - 1] + evalGrid[i + 1][j] + evalGrid[i + 1][j + 1];

      bool alive = evalGrid[i][j];
      bool next = (sum == 3) || (sum == 2 && alive);
      resultGrid[i][j] = next;
      stateChanged |= (alive != next);
    }
  }

  return stateChanged;
}

int main(int argc, char **argv) {
  if (argc != 5) {
    printf("Usage: %s <rows> <cols> <numGenerations> <startingPercent>\n", argv[0]);
    exit(-1);
  }

  srand((unsigned)time(NULL));

  int rows = atoi(argv[1]) + 2; // Padding for ghost cells
  int cols = atoi(argv[2]) + 2;
  int numGenerations = atoi(argv[3]);
  int startingPercent = atoi(argv[4]);

  // Allocate memory for arrays. (Keeps ghost cells in mind.)
  bool **grid1 = Alloc2DBoolArray(rows, cols);
  bool **grid2 = Alloc2DBoolArray(rows, cols);

  Fill2DArrayWithRandomValues(grid1, rows, cols, startingPercent); // Initialize starting state given percent that should be alive

  int iteration = 1;
  bool stateChanged;
  #ifdef DEBUG
  print_grid(grid1, rows, cols);
  #endif

  double starttime = gettime();

  // Main loop alternates between grids to save on memory allocation.
  // Starts by evaluating 1 storing result in two
  // Then evaluates 2, stores result in 1, etc.
  do {
    if (iteration % 2 != 0) {
      // Evaluate grid1 -> grid2
      stateChanged = EvaluateState(grid1, grid2, rows, cols);
      #ifdef DEBUG
      print_grid(grid2, rows,cols);
      #endif

    } else {
      // Evaluate grid2 -> grid1
      stateChanged = EvaluateState(grid2, grid1, rows, cols);
      #ifdef DEBUG
      print_grid(grid1, rows,cols);
      #endif
    }

    if (!stateChanged) break;
    
    iteration++;
  } while (iteration <= numGenerations);

  double endtime = gettime();

  printf("Time taken for a %d x %d grid and %d out of %d generations\n%lf seconds\n",
         rows, cols, iteration - 1, numGenerations, endtime - starttime);

  Free2DArray(grid1);
  Free2DArray(grid2);

  return 0;
}