/*
Name: Cole Kelley
Email: Cwkelley1@crimson.ua.edu
Course Section: CS 481 
Homework #: 1
Instructions to compile the program: gcc -Wall -O3 -o life main.c 
Instructions to run the program: ./life 1000 1000 1000 33 
(arguments: rows, cols, generations, starting percentage (percentage of cells set to true at first iteration))
(To Debug, run with the flag -DDEBUG)

This is the unoptimized solution.
*/

#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <stdbool.h>

double gettime(void) {
  struct timeval tval;

  gettimeofday(&tval, NULL);

  return( (double)tval.tv_sec + (double)tval.tv_usec/1000000.0 );
}

// ON initilization, sets everything to false
bool **Alloc2DBoolArray(int rows, int cols) {
  bool **array = malloc(rows * sizeof(bool*));
  if (!array) return NULL;

  bool *data = calloc(rows * cols, sizeof(bool));
  if (!data) 
  {
      free(array);
      return NULL;
  }

  for (size_t i = 0; i < rows; i++)
    array[i] = data + i * cols;
  
  return array;
}

// Pointer to array and %of array to fill
// Need to pass start which will be [1][1] and give it dangit how the heck do we do this with ghost cells?
void Fill2DArrayWithRandomAndGhostValues (bool **array2D, int rows, int cols, int percent)
{
  if (percent < 0 || percent > 100)
  {
    printf("Error! Percent should be between 0 and 100.\nValue: %d\n", percent);
    return;
  }

  for (int i = 1; i < rows - 1; i++)
  {
    for (int j = 1; j < cols - 1; j++)
    {
      array2D[i][j] = (rand() % 100 < percent);
    }
  }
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

void Free2DArray(bool **array)
{
  if (!array) return;
  free(array[0]);
  free(array);
}

int SumOfSurroundingCells(bool **sourceArray, int x, int y)
{
  const int xValues[] = {-1,0,1,1,1,0,-1,-1}; // 8 (0,7)
  const int yValues[] = {-1,-1,-1,0,1,1,1,0};
  int sum = 0;

  for (int i = 0; i < 8; i++)
  {
    int xVal = xValues[i];
    int yVal = yValues[i];
    if (sourceArray[x + xVal][y + yVal])
    {
      sum = sum + 1;
    }
  }

  return sum;
}

bool DetermineNextValue(bool **sourceArray, int x, int y)
{
  int surroundingSum = SumOfSurroundingCells(sourceArray, x, y);
  
  if (sourceArray[x][y]) // cell is alive
  {
    if (surroundingSum <= 3 && surroundingSum >= 2)
    {
      return true;
    }
    return false;
  }
  else
  {
    if (surroundingSum == 3)
      return true;
    return false;
  }
}

bool EvaluateState(bool **evalGrid, bool **resultGrid, int rows, int cols)
{
  // Error checking to ensure the grids are the same size and match with rows and cols
  bool stateIsDif = false;

  for (int i = 1; i < rows - 1; i++)
  {
    for(int j = 1; j < cols - 1; j++)
    {
      resultGrid[i][j] = DetermineNextValue(evalGrid, i, j);
      if (!stateIsDif && evalGrid[i][j] != resultGrid[i][j])
        stateIsDif = true;
    }
  }

  return stateIsDif;
}



int main(int argc, char **argv) 
{
    int numGenerations, rows, cols, startingPercent;
    double starttime, endtime;

    if (argc != 5) {
      printf("Usage: %s <N>\n", argv[0]);
      printf("%d", argc);
      exit(-1);
    }
    // Probably could use some better error handling
    srand((unsigned)time(NULL));
    rows = atoi(argv[1]);
    cols = atoi(argv[2]);
    numGenerations = atoi(argv[3]);
    startingPercent = atoi(argv[4]);

    // The two frames we will switch between.
    bool **grid1 = Alloc2DBoolArray(rows + 2, cols + 2);
    bool **grid2 = Alloc2DBoolArray(rows + 2, cols + 2);

    Fill2DArrayWithRandomAndGhostValues(grid1, rows + 2, cols + 2, startingPercent);

    int iteration = 1;
    bool stateChanged = false;

    starttime = gettime();
    #ifdef DEBUG
    print_grid(grid1, rows + 2, cols +2);
    #endif
    while (iteration <= numGenerations)
    { 
      // This will be the main loop
      // evaluate
      if (iteration % 2 != 0)
      {
        // Evaluate grid 1, storing the result in grid 2
        stateChanged = EvaluateState(grid1, grid2, rows + 2, cols +2);
        #ifdef DEBUG
        print_grid(grid2, rows + 2, cols +2);
        #endif
      }
      else
      {
        // Evaluate grid 2, storing teh result in grid 1
        stateChanged = EvaluateState(grid2, grid1, rows + 2, cols +2);
        #ifdef DEBUG
        print_grid(grid1, rows + 2, cols +2);
        #endif
      }

      if (!stateChanged)
        break;

      iteration++;
    }
    endtime = gettime();

    printf("Time taken for a %d x %d grid and %d out of %d generations\n%lf seconds\n", rows, cols, iteration, numGenerations, endtime-starttime);

    Free2DArray(grid1);
    Free2DArray(grid2);

    return 0;
}