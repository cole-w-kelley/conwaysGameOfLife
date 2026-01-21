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
#include <unordered_map>
#include "hash_tuple.h"
#include "Cell.h"

using namespace std;
using Pos       = std::tuple<int, int>;
using InnerMap  = std::unordered_map<Pos, Cell*, hash_tuple::hash<Pos>>;
using CellStateMap = std::unordered_map<CellState, InnerMap, hash_tuple::hash<CellState>>;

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
void SetNeighborCountsAndEvaluate(std::vector<std::vector<Cell>>& grid, CellStateMap& cellStateMap)
{
    int rows = grid.size();
    int cols = grid[0].size();

    for (int i = 1; i < rows - 1; i++) {
        for (int j = 1; j < cols - 1; j++) {
            grid[i][j].SetNeighborCountAndState(grid);
            cellStateMap[grid[i][j].GetState()][{i, j}] = &grid[i][j];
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
    CellStateMap cellStateMap;


    FillGridWithRandomAndGhostValues(grid, startingPercent);
    SetNeighborCountsAndEvaluate(grid, cellStateMap);
  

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

    for (const auto& outer : cellStateMap) {
        CellState state = outer.first;
        const auto& inner_map = outer.second;

        std::cout << cellStateToString(state) << ": " 
                  << inner_map.size() << " cells\n";

        for (const auto& inner : inner_map) {
            int row = std::get<0>(inner.first);
            int col = std::get<1>(inner.first);
            std::cout << "  -> (" << row << ", " << col << ")\n";
        }
        std::cout << "\n";
    }

    return 0;
}