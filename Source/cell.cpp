#include "Cell.h"


// helper
CellState GetStateForCell(int neighborCount, bool isAlive)
{
    if (isAlive)
    {
        if (neighborCount == 2 || neighborCount == 3)
            return CellState::StayingAlive;
        else
            return CellState::AliveButDying;
    }
    else
    {
        if (neighborCount == 3)
            return CellState::DeadButAnimating;
        else
            return CellState::StayingDead;
    }
}

Cell::Cell(CellState initialState, bool alive, unsigned char initialNeighborCount, bool isGhostCell, std::tuple<int, int> coordinates)
    : _state(initialState), _neighborCount(initialNeighborCount), _alive(alive), _ghostCell(isGhostCell), _xCoord(std::get<0>(coordinates)), _yCoord(std::get<1>(coordinates))
{
}

CellState Cell::GetState() const
{
    return _state;
}

void Cell::SetState(CellState newState)
{
    _state = newState;
}
void Cell::SetAlive(bool alive, bool alsoEvalState)
{
    _alive = alive;
    if (alsoEvalState)
        _state = GetStateForCell(_neighborCount, _alive);
}


unsigned char Cell::GetNeighborCount() const
{
    return _neighborCount;
}

void Cell::SetNeighborCount(unsigned char newCount)
{
    _neighborCount = newCount;
    //EvaluateState();
}

int Cell::CalculateSumOfSurroundingCells(const std::vector<std::vector<Cell>>& grid) const
{
    int sum = 0;

    for (const auto& offset : neighborOffsets)
    {
        int dx = _xCoord + std::get<0>(offset);
        int dy = _yCoord + std::get<1>(offset);
        if (grid[dx][dy].IsAlive())
            ++sum;
    }
    return sum;
}


void Cell::SetNeighborCountAndState(const std::vector<std::vector<Cell>>& grid)
{
    SetNeighborCount(static_cast<unsigned char>(CalculateSumOfSurroundingCells(grid)));
    _state = GetStateForCell(_neighborCount, _alive);
}

// Returns true if state changed.
bool Cell::DecrimentNeighborCountAndEvaluateState()
{
    --_neighborCount;
    bool change = EvaluateState();
    return change;
}

bool Cell::IncrementNeighborCountAndEvaluateState()
{
    ++_neighborCount;
    bool change = EvaluateState();
    return change;
}


bool Cell::EvaluateState()
{
    CellState oldState = _state;
    CellState newState = GetStateForCell(_neighborCount, _alive);
    if (newState != oldState)
    {
        _state = newState;
        return true;
    }
    return false;
}

void Cell::KillCell(std::vector<std::vector<Cell>>& grid)
{
    if (!_alive)
        return;

    _alive = false;
    NotifyNeighborsOfDeath(grid);
}

void Cell::ReviveCell(std::vector<std::vector<Cell>>& grid)
{
    if (_alive)
        return;

    _alive = true;
    NotifyNeighborsOfRevival(grid);
}

void Cell::NotifyNeighborsOfDeath(std::vector<std::vector<Cell>>& grid)
{
    for (std::tuple<int, int> coord : neighborOffsets)
    {
        int dx = std::get<0>(coord) + _xCoord;
        int dy = std::get<1>(coord) + _yCoord;
        Cell& neighbor = grid[dx][dy];
        if (!neighbor.IsGhostCell())
            neighbor.DecrimentNeighborCountAndEvaluateState();
    }
}

void Cell::NotifyNeighborsOfRevival(std::vector<std::vector<Cell>>& grid)
{
    for (std::tuple<int, int> coord : neighborOffsets)
    {
        int dx = std::get<0>(coord) + _xCoord;
        int dy = std::get<1>(coord) + _yCoord;
        Cell& neighbor = grid[dx][dy];
        if (!neighbor.IsGhostCell())
            neighbor.IncrementNeighborCountAndEvaluateState();
    }
}

Cell::~Cell()
{
}

