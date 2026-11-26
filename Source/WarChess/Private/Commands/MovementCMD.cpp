#include "Commands/MovementCMD.h"

#include "Board/Board.h"
#include "Grid/HexMathLibrary.h"
#include "Unit/Unit.h"

bool FMovementCMD::MoveTo(
    UBoard& Board,
    FUnit& Unit,
    const FHexCoord& TargetCell
)
{
    FHexCoord SourceCell;
    if (!Board.GetUnitCell(Unit.UnitID, SourceCell) || !Board.MoveUnit(Unit.UnitID, TargetCell))
    {
        return false;
    }
    // 单线程同步提交，返回成功时位置与朝向一致；失败不提前转向。
    Unit.FacingDirection = UHexMathLibrary::GetFacingDirection(SourceCell, TargetCell);
    return true;
}
