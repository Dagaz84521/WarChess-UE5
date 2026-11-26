#pragma once

#include "CoreMinimal.h"
#include "Attribute/WarChessAttributeSet.h"
#include "Grid/HexMathLibrary.h"

/** 单位逻辑数据，每个实例独立持有属性集；位置由 Board 维护。 */
struct WARCHESS_API FUnit
{
    // 本场战斗内唯一且不复用的单位实例 ID；有效值为非负数。
    int32 UnitID = INDEX_NONE;

    // 所属队伍；INDEX_NONE 表示尚未设置。
    int32 TeamID = INDEX_NONE;

    // 六边形逻辑朝向；属于离散战斗状态，不参与数值属性的 Modifier 计算。
    EHexDirection FacingDirection = EHexDirection::Right;

    FWarChessAttributeSet Attributes;

    // 适配现有整数费用寻路；剩余额度只存于移动资源中。
    int32 GetMovePoint() const { return FMath::FloorToInt(Attributes.GetMovement().GetCurrentValue()); }
};
