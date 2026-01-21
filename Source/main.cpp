/*
Compile: 
g++ -Wall -Wextra -Wpedantic -O3 -std=c++17 Source/main.cpp Source/Cell.cpp -o mainCpp
Run:
./mainCpp 1000 1000 1000 33 // rows, cols, generations, starting percent alive
*/


#include <iostream>
#include <ctime>
#include <cstdlib>
#include <vector>
#include "Cell.h"

using namespace std;

string cellStateToString(CellState state) 
{
      switch(state) {
        case CellState::StayingDead: return "StayingDead";
        case CellState::StayingAlive: return "StayingAlive";
        case CellState::AliveButDying: return "AliveButDying";
        case CellState::DeadButAnimating: return "DeadButAnimating";
        default: return "Unknown";
      }
}

void FillGridWithRandomAndGhostValues(std::vector<std::vector<Cell>>& grid, int percent)
{
    if (percent < 0 || percent > 100) {
        cout << "Error! Percent should be between 0 and 100.\nValue: " << percent << endl;
        return;
    }

    int rows = grid.size();
    int cols = grid[0].size();

    for (int i = 1; i < rows - 1; i++) {
        for (int j = 1; j < cols - 1; j++) {
            grid[i][j].SetAlive(rand() % 100 < percent);
            grid[i][j].SetCoordinates(i, j);
            grid[i][j].SetGhostCell(false);
        }
    }
}
// We cant do this in the fill function because neighboring cells might not have alive status set yet and so the evaluation would be off
void SetNeighborCountsAndEvaluate(std::vector<std::vector<Cell>>& grid)
{
    int rows = grid.size();
    int cols = grid[0].size();

    for (int i = 1; i < rows - 1; i++) {
        for (int j = 1; j < cols - 1; j++) {
            grid[i][j].SetNeighborCountAndState(grid);
        }
    }
}


int main(int argc, char** argv)
{
    int numGenerations, rows, cols, startingPercent;
    double starttime, endtime;

    if (argc != 5) {
      cout << "Usage: " << argv[0] << " <N>" << endl;
      cout << argc << endl;
      exit(-1);
    }

    // Probably could use some better error handling
    srand((unsigned)time(NULL));
    rows = atoi(argv[1]) + 2; // +2 padding for ghost cells
    cols = atoi(argv[2]) + 2;
    numGenerations = atoi(argv[3]);
    startingPercent = atoi(argv[4]);

    std::vector<std::vector<Cell>> grid(rows, std::vector<Cell>(cols));
    
    FillGridWithRandomAndGhostValues(grid, startingPercent);
    SetNeighborCountsAndEvaluate(grid);

    // Print grid values for debugging
    for (int i = 0; i < rows; i++) {
      for (int j = 0; j < cols; j++) {
        cout << (grid[i][j].IsAlive() ? "X" : ".");
      }
      cout << endl;
    }

    for (int i = 0; i < rows; i++) {
      for (int j = 0; j < cols; j++) {
      cout << cellStateToString(grid[i][j].GetState()) << " ";
      }
      cout << endl;
    }

    return 0;
}