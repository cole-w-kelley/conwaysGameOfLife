/*
Compile: 
g++ -Wall -Wextra -Wpedantic -O3 -std=c++17 Source/main.cpp Source/Cell.cpp -o mainCpp
g++ -DDEBUG -Wall -Wextra -Wpedantic -O3 -std=c++17 Source/main.cpp Source/Cell.cpp -o mainCppDebug
Run:
./mainCpp 1000 1000 1000 33 // rows, cols, generations, starting percent alive
./mainCppDebug 1000 1000 1000 33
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
        case CellState::StayingDead: return "3";
        case CellState::StayingAlive: return "2";
        case CellState::AliveButDying: return "0";
        case CellState::DeadButAnimating: return "1";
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
            grid[i][j].SetAlive(rand() % 100 < percent, false);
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

void UpdateCollection(CellStateMap& cellStateMap, std::vector<Pos>& posToUpdate, std::vector<std::vector<Cell>>& grid, bool aliveStatus)
{
  
  
  for (const auto& pos : posToUpdate) {
    int x = std::get<0>(pos);
    int y = std::get<1>(pos);
    Cell& cell = grid[x][y];
    CellState oldState = cell.GetState();
    
    // Change the cell's alive status
    cell.SetAlive(aliveStatus, true);  // Changed to true - let it evaluate
    
    CellState newCellState = cell.GetState();
    cellStateMap[oldState].erase(pos);
    cellStateMap[newCellState][pos] = &cell;

    // Notify neighbors of the change
    for (int i = 0; i < 8; ++i) {
      int dx = std::get<0>(neighborOffsets[i]);
      int dy = std::get<1>(neighborOffsets[i]);
      int nx = x + dx;
      int ny = y + dy;

      Cell& neighbor = grid[nx][ny];
      if (neighbor.IsGhostCell()) continue;

      CellState neighborOldState = neighbor.GetState();
      bool neighborStateChanged;
      
      if (aliveStatus) {
          // Cell is becoming alive, increment neighbor's count
          neighborStateChanged = neighbor.IncrementNeighborCountAndEvaluateState();
      } else {
          // Cell is dying, decrement neighbor's count
          neighborStateChanged = neighbor.DecrimentNeighborCountAndEvaluateState();
      }

      if (neighborStateChanged) {
          CellState neighborNewState = neighbor.GetState();
          cellStateMap[neighborOldState].erase({nx, ny});
          cellStateMap[neighborNewState][{nx, ny}] = &neighbor;
      }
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
    
    int iterations = 1;

    while (iterations <= numGenerations)
    {
      #ifdef DEBUG
      for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
          cout << (grid[i][j].IsAlive() ? "X" : ".");
        }
        cout << endl;
      }
      cout << endl;
      #endif


      InnerMap& aliveButDying = cellStateMap[CellState::AliveButDying];
      InnerMap& deadButAnimating = cellStateMap[CellState::DeadButAnimating];
      if (aliveButDying.empty() && deadButAnimating.empty())
          break;

      std::vector<Pos> toKill;
      for (const auto& pair : aliveButDying) {
          toKill.push_back(pair.first);
      }
      std::vector<Pos> toRevive;
      for (const auto& pair : deadButAnimating) {
          toRevive.push_back(pair.first);
      }

      if (!deadButAnimating.empty())
          UpdateCollection(cellStateMap, toRevive, grid, true); // Animate cells

      if (!aliveButDying.empty())
          UpdateCollection(cellStateMap, toKill, grid, false); // Kill cells
      
      iterations++;
    }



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