#include "Movement/MovementCMD.h"

#include "Board/Board.h"

bool FMovementCMD::MoveTo(
    UBoard& Board,
    int32 UnitID,
    const FHexCoord& TargetCell
)
{
    return Board.MoveUnit(UnitID, TargetCell);
}
