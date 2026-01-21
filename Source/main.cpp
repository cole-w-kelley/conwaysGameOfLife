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
#include <unordered_set>
#include <queue>
#include "hash_tuple.h"
#include "Cell.h"

using namespace std;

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

void SetNeighborCountsAndEvaluate(std::vector<std::vector<Cell>>& grid, std::unordered_set<Cell*>& stayingAlive, std::unordered_set<Cell*>& stayingDead, std::queue<Cell*>& deadButReviving, std::queue<Cell*>& aliveButDying)
{
    int rows = grid.size();
    int cols = grid[0].size();

    for (int i = 1; i < rows - 1; i++) {
        for (int j = 1; j < cols - 1; j++) {
            grid[i][j].SetNeighborCountAndState(grid);
            switch(grid[i][j].GetState())
            {
                case CellState::StayingAlive:
                    stayingAlive.insert(&grid[i][j]);
                    break;
                case CellState::StayingDead:
                    stayingDead.insert(&grid[i][j]);
                    break;
                case CellState::AliveButDying:
                    aliveButDying.push(&grid[i][j]);
                    break;
                case CellState::DeadButAnimating:
                    deadButReviving.push(&grid[i][j]);
                    break;
            }
        }
    }
}

struct Coord {
    int x, y;
};

void UpdateCollectionNew(std::unordered_set<Cell*>& stayingAlive, std::unordered_set<Cell*>& stayingDead, std::queue<Cell*>& deadButReviving, std::queue<Cell*>& aliveButDying, std::vector<std::vector<Cell>>& grid)
{
    std::unordered_set<Cell*> cellSetToMakeAlive;
    std::unordered_set<Cell*> cellSetToMakeDead;

    while (!aliveButDying.empty())
    {
        Cell* cell = aliveButDying.front();
        aliveButDying.pop();
        cell->SetAlive(false, true);
        //CellState newState = cell->GetState();
        stayingDead.insert(cell); // It alwasy goes to staying dead after dying
        
        // Update Neighbors
        for (int i = 0; i < 8; ++i) {
            int dx = std::get<0>(neighborOffsets[i]);
            int dy = std::get<1>(neighborOffsets[i]);
            int nx = cell->xCoordinate() + dx;
            int ny = cell->yCoordinate() + dy;

            Cell& neighbor = grid[nx][ny];
            if (neighbor.IsGhostCell()) continue;

            CellState neighborOldState = neighbor.GetState();
            bool neighborStateChanged = neighbor.DecrimentNeighborCountAndEvaluateState();
            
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

    while (!deadButReviving.empty())
    {
        Cell* cell = deadButReviving.front();
        deadButReviving.pop();
        cell->SetAlive(true, true);
        //CellState newState = cell->GetState();
        stayingAlive.insert(cell); // It alwasy goes to staying dead after dying
        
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

    // Clear the old queues completely - don't add to the queues we just processed
    // The queues should be empty at this point, but clear them just to be safe
    while (!aliveButDying.empty()) aliveButDying.pop();
    while (!deadButReviving.empty()) deadButReviving.pop();

    // Refill with ONLY the next generation's scheduled changes
    for (Cell* cell : cellSetToMakeDead)
    {
        aliveButDying.push(cell);
    }
    for (Cell* cell : cellSetToMakeAlive)
    {
        deadButReviving.push(cell);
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

    
    std::unordered_set<Cell*> stayingAlive;
    std::unordered_set<Cell*> stayingDead;
    std::queue<Cell*> deadButReviving;
    std::queue<Cell*> aliveButDying;

    FillGridWithRandomAndGhostValues(grid, startingPercent);
    SetNeighborCountsAndEvaluate(grid, stayingAlive, stayingDead, deadButReviving, aliveButDying);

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

      if (aliveButDying.empty() && deadButReviving.empty())
          break;

      UpdateCollectionNew(stayingAlive, stayingDead, deadButReviving,  aliveButDying, grid);
      
      iterations++;
    }

    endtime = clock();
    cout << "Completed " << iterations - 1 << " iterations." << endl;
    cout << "Time taken: " << (endtime - starttime) / CLOCKS_PER_SEC << " seconds." << endl;



    return 0;
}