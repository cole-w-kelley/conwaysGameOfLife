#include "Cell.h"

Cell::Cell(CellState initialState, bool alive, unsigned char initialNeighborCount, bool isGhostCell, std::tuple<int, int> coordinates)
    : _state(initialState), _neighborCount(initialNeighborCount), _alive(alive), _ghostCell(isGhostCell), _coordinates(coordinates)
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

unsigned char Cell::GetNeighborCount() const
{
    return _neighborCount;
}

void Cell::SetNeighborCount(unsigned char newCount)
{
    _neighborCount = newCount;
    EvaluateState();
}

int Cell::CalculateSumOfSurroundingCells(const std::vector<std::vector<Cell>>& grid) const
{
    int sum = 0;
    int x = std::get<0>(_coordinates);
    int y = std::get<1>(_coordinates);

    for (const auto& offset : neighborOffsets)
    {
        int dx = x + std::get<0>(offset);
        int dy = y + std::get<1>(offset);
        if (grid[dx][dy].IsAlive())
            ++sum;
    }
    return sum;
}

void Cell::SetNeighborCountAndState(const std::vector<std::vector<Cell>>& grid)
{
    SetNeighborCount(static_cast<unsigned char>(CalculateSumOfSurroundingCells(grid)));
    if(_alive)
    {
        if (_neighborCount == 2 || _neighborCount == 3)
            _state = CellState::StayingAlive;
        else
            _state = CellState::AliveButDying;
    }
    else
    {
        if (_neighborCount == 3)
            _state = CellState::DeadButAnimating;
        else
            _state = CellState::StayingDead;
    }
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
    switch (_state)
    {
        case CellState::StayingAlive:
            if (_neighborCount < 2 || _neighborCount > 3)
            {
                _state = CellState::AliveButDying;
                return true;
            }
            return false;
        case CellState::StayingDead:
            if (_neighborCount == 3)
            {
                _state = CellState::DeadButAnimating;
                return true;
            }
            return false;
        case CellState::AliveButDying:
            if (_neighborCount == 2 || _neighborCount == 3)
            {
                _state = CellState::StayingAlive;
                return true;
            }
            return false;
        case CellState::DeadButAnimating:
            if (_neighborCount != 3)
            {
                _state = CellState::StayingDead;
                return true;
            }
            return false;
        default:
            return false;
    }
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
        int dx = std::get<0>(coord) + std::get<0>(_coordinates);
        int dy = std::get<1>(coord) + std::get<1>(_coordinates);
        Cell& neighbor = grid[dx][dy];
        if (!neighbor.IsGhostCell())
            neighbor.DecrimentNeighborCountAndEvaluateState();
    }
}

void Cell::NotifyNeighborsOfRevival(std::vector<std::vector<Cell>>& grid)
{
    for (std::tuple<int, int> coord : neighborOffsets)
    {
        int dx = std::get<0>(coord) + std::get<0>(_coordinates);
        int dy = std::get<1>(coord) + std::get<1>(_coordinates);
        Cell& neighbor = grid[dx][dy];
        if (!neighbor.IsGhostCell())
            neighbor.IncrementNeighborCountAndEvaluateState();
    }
}

Cell::~Cell()
{
}

