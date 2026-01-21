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

void UpdateCollectionNew(std::vector<std::vector<Cell>>& grid, std::unordered_set<Cell*>& stayingAlive, std::unordered_set<Cell*>& stayingDead, std::queue<Cell*>& deadButReviving, std::queue<Cell*>& aliveButDying) {
    std::vector<Cell*> died;
    std::vector<Cell*> revived;

    // Phase 1: Apply all changes to alive status, update state to staying, and move to staying sets
    while (!aliveButDying.empty()) {
        Cell* cell = aliveButDying.front();
        aliveButDying.pop();
        cell->SetAlive(false, true);
        cell->SetState(CellState::StayingDead);  // Assuming you add a SetState method (see note below)
        stayingDead.insert(cell);
        died.push_back(cell);
    }

    while (!deadButReviving.empty()) {
        Cell* cell = deadButReviving.front();
        deadButReviving.pop();
        cell->SetAlive(true, true);
        cell->SetState(CellState::StayingAlive);  // Assuming SetState (see note)
        stayingAlive.insert(cell);
        revived.push_back(cell);
    }

    // Phase 2: Update neighbor counts and collect affected cells
    std::unordered_set<Cell*> affected;
    for (Cell* cell : died) {
        for (int i = 0; i < 8; ++i) {
            int dx = std::get<0>(neighborOffsets[i]);
            int dy = std::get<1>(neighborOffsets[i]);
            int nx = cell->xCoordinate() + dx;
            int ny = cell->yCoordinate() + dy;
            Cell& neighbor = grid[nx][ny];
            if (neighbor.IsGhostCell()) continue;
            neighbor.SetNeighborCount(neighbor.GetNeighborCount() - 1);  // Assuming a setter/getter for neighbor_count (see note)
            affected.insert(&neighbor);
        }
    }

    for (Cell* cell : revived) {
        for (int i = 0; i < 8; ++i) {
            int dx = std::get<0>(neighborOffsets[i]);
            int dy = std::get<1>(neighborOffsets[i]);
            int nx = cell->xCoordinate() + dx;
            int ny = cell->yCoordinate() + dy;
            Cell& neighbor = grid[nx][ny];
            if (neighbor.IsGhostCell()) continue;
            neighbor.SetNeighborCount(neighbor.GetNeighborCount() + 1);
            affected.insert(&neighbor);
        }
    }

    // Phase 3: Re-evaluate affected cells and update collections if state changes
    for (Cell* cell : affected) {
        CellState old_state = cell->GetState();
        cell->EvaluateState();  // Updates state based on current alive and neighbor_count
        CellState new_state = cell->GetState();
        if (new_state == old_state) continue;

        // Erase from old location
        switch (old_state) {
            case CellState::StayingAlive:
                stayingAlive.erase(cell);
                break;
            case CellState::StayingDead:
                stayingDead.erase(cell);
                break;
            // No need for changing cases here, as queues are empty post-apply
            default:
                break;
        }

        // Insert to new location
        switch (new_state) {
            case CellState::StayingAlive:
                stayingAlive.insert(cell);
                break;
            case CellState::StayingDead:
                stayingDead.insert(cell);
                break;
            case CellState::AliveButDying:
                aliveButDying.push(cell);
                break;
            case CellState::DeadButAnimating:
                deadButReviving.push(cell);
                break;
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

      UpdateCollectionNew(grid, stayingAlive, stayingDead, deadButReviving,  aliveButDying);
      
      iterations++;
    }

    endtime = clock();
    cout << "Completed " << iterations - 1 << " iterations." << endl;
    cout << "Time taken: " << (endtime - starttime) / CLOCKS_PER_SEC << " seconds." << endl;



    return 0;
}