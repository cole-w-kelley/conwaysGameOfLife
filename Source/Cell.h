
#ifndef CELL_H
#define CELL_H

#include <cstdint>
#include <tuple>
#include <vector>



enum class CellState
{
    StayingAlive,      // When cells is alive and neighbor count is 2 or 3
    StayingDead,       // When cell is dead and neighbor count is not 3
    AliveButDying,     // When cell is alive but neighbor count is not 2 or 3  ---> these two are the only states during which a cell must change state
    DeadButAnimating,  // When cell is dead and neighbor count is 3            --^
};

static constexpr unsigned char MaxNeighbors = 8;
const std::tuple<int, int> neighborOffsets[MaxNeighbors] = {
    {-1, -1}, {-1, 0}, {-1, 1},
    {0, -1},          {0, 1},
    {1, -1},  {1, 0},  {1, 1}
};

class Cell
{
    private:
        CellState _state;
        unsigned char _neighborCount; // Treat this as a number?
        bool _alive;
        bool _ghostCell;
        int _xCoord;
        int _yCoord;

    public:
        explicit Cell(CellState initialState = CellState::StayingDead, bool alive = false,
                      unsigned char initialNeighborCount = 0, bool isGhostCell = true, std::tuple<int, int> coordinates = std::make_tuple(0, 0));
        ~Cell();

        CellState GetState() const;
        unsigned char GetNeighborCount() const;

        void SetCoordinates(int x, int y) { _xCoord = x; _yCoord = y; }
        void SetState(CellState newState);
        void SetNeighborCount(unsigned char newCount);

        void SetAlive(bool alive, bool alsoEvalState);
        void SetGhostCell(bool isGhost) { _ghostCell = isGhost; }
        bool IsGhostCell() const { return _ghostCell; }
        bool IsAlive() const { return _alive; }
        bool DecrimentNeighborCountAndEvaluateState();
        bool IncrementNeighborCountAndEvaluateState();
        bool EvaluateState();
        int CalculateSumOfSurroundingCells(const std::vector<std::vector<Cell>>& grid) const;
        void SetNeighborCountAndState(const std::vector<std::vector<Cell>>& grid);
        int xCoordinate() const { return _xCoord; }
        int yCoordinate() const { return _yCoord; }
        std::tuple<int, int> GetCoordinates() const { return std::make_tuple(_xCoord, _yCoord); }

        void KillCell(std::vector<std::vector<Cell>>& grid);
        void ReviveCell(std::vector<std::vector<Cell>>& grid);
        void NotifyNeighborsOfDeath(std::vector<std::vector<Cell>>& grid);
        void NotifyNeighborsOfRevival(std::vector<std::vector<Cell>>& grid);


};

#endif
