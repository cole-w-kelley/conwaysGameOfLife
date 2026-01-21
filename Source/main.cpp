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
#include <unordered_set>
#include <queue>
#include "hash_tuple.h"
#include "Cell.h"

using namespace std;
using InnerMap  = std::unordered_map<int, std::unordered_map<int, Cell*>>;
using CellStateMap = std::unordered_map<CellState, InnerMap>;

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

void SetNeighborCountsAndEvaluate(std::vector<std::vector<Cell>>& grid, CellStateMap& cellStateMap)
{
    int rows = grid.size();
    int cols = grid[0].size();

    for (int i = 1; i < rows - 1; i++) {
        for (int j = 1; j < cols - 1; j++) {
            grid[i][j].SetNeighborCountAndState(grid);
            cellStateMap[grid[i][j].GetState()][i][j] = &grid[i][j];
        }
    }
}

struct Coord {
    int x, y;
};

void UpdateCollection(CellStateMap& cellStateMap, std::vector<Coord>& coordsToUpdate, std::vector<std::vector<Cell>>& grid, bool aliveStatus)
{
  for (const auto& coord : coordsToUpdate) {
    int x = coord.x;
    int y = coord.y;
    Cell& cell = grid[x][y];
    CellState oldState = cell.GetState();
    
    // Change the cell's alive status
    cell.SetAlive(aliveStatus, true);
    
    CellState newCellState = cell.GetState();
    cellStateMap[oldState][x].erase(y);
    cellStateMap[newCellState][x][y] = &cell;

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
          neighborStateChanged = neighbor.IncrementNeighborCountAndEvaluateState();
      } else {
          neighborStateChanged = neighbor.DecrimentNeighborCountAndEvaluateState();
      }

      if (neighborStateChanged) {
          CellState neighborNewState = neighbor.GetState();
          cellStateMap[neighborOldState][nx].erase(ny);
          cellStateMap[neighborNewState][nx][ny] = &neighbor;
      }
    }
  }
}

bool UpdateCollectionNew(std::unordered_set<Cell*>& stayingAlive, std::unordered_set<Cell*>& stayingDead, std::queue<Cell*>& deadButReviving, std::queue<Cell*>& aliveButDying, std::vector<std::vector<Cell>>& grid)
{
    int lengthAlive = aliveButDying.size();
    int lengthDead = deadButReviving.size();
    if (lengthAlive == 0 && lengthDead == 0)
        return false;
    
    std::unordered_set<Cell*> cellSetToMakeAlive;
    std::unordered_set<Cell*> cellSetToMakeDead;

    while (!aliveButDying.empty())
    {
        Cell* cell = aliveButDying.front();
        aliveButDying.pop();
        cell->SetAlive(false, true);
        //CellState newState = cell->GetState();
        stayingDead.push(cell); // It alwasy goes to staying dead after dying
        
        // Update Neighbors
        for (int i = 0; i < 8; ++i) {
            int dx = std::get<0>(neighborOffsets[i]);
            int dy = std::get<1>(neighborOffsets[i]);
            int nx = cell->xCoordinate() + dx;
            int ny = cell->yCoordinate() + dy;

            Cell& neighbor = grid[nx][ny];
            if (neighbor.IsGhostCell()) continue;

            CellState neighborOldState = neighbor.GetState();
            bool neighborStateChanged = neighbor.IncrementNeighborCountAndEvaluateState();
            
            if (!neighborStateChanged)
                continue;
            

            switch (neighborOldState)
            {
                case CellState::StayingAlive:
                    stayingAlive.erase(&neighbor);
                    break;
                case CellState::StayingDead:
                    stayingDead.erase(&neighbor);
                    break;
                case CellState::AliveButDying:
                    cellSetToMakeDead.erase(&neighbor);
                    break;
                case CellState::DeadButAnimating:
                    cellSetToMakeAlive.erase(&neighbor); // Might have been scheduled to be revived
                    break;
            }
            switch (neighbor.GetState())
            {
                case CellState::StayingAlive:
                    stayingAlive.insert(&neighbor);
                    break;
                case CellState::StayingDead:
                    stayingDead.insert(&neighbor);
                    break;
                case CellState::AliveButDying:
                    cellSetToMakeDead.insert(&neighbor);
                    break;
                case CellState::DeadButAnimating:
                    cellSetToMakeAlive.insert(&neighbor);
                    break;
            }
        }
    }


  return true;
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

    starttime = clock();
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

      std::vector<Coord> toKill;
      for (const auto& xPair : aliveButDying) {
          int x = xPair.first;
          for (const auto& yPair : xPair.second) {
              int y = yPair.first;
              toKill.push_back({x, y});
          }
      }
      std::vector<Coord> toRevive;
      for (const auto& xPair : deadButAnimating) {
          int x = xPair.first;
          for (const auto& yPair : xPair.second) {
              int y = yPair.first;
              toRevive.push_back({x, y});
          }
      }

      if (!toRevive.empty())
          UpdateCollection(cellStateMap, toRevive, grid, true);

      if (!toKill.empty())
          UpdateCollection(cellStateMap, toKill, grid, false);
      
      iterations++;
    }

    endtime = clock();
    cout << "Completed " << iterations - 1 << " iterations." << endl;
    cout << "Time taken: " << (endtime - starttime) / CLOCKS_PER_SEC << " seconds." << endl;



    return 0;
}