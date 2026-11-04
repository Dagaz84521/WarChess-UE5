#pragma once

#include "CoreMinimal.h"
#include "Attribute/WarChessAttributeSet.h"

/** 单位逻辑数据，每个实例独立持有属性集；位置由 Board 维护。 */
struct WARCHESS_API FUnit
{
    // 本场战斗内唯一且不复用的单位实例 ID；有效值为非负数。
    int32 UnitID = INDEX_NONE;

    // 所属队伍；INDEX_NONE 表示尚未设置。
    int32 TeamID = INDEX_NONE;

    FWarChessAttributeSet Attributes;

    // 适配现有整数费用寻路；剩余额度只存于移动资源中。
    int32 GetMovePoint() const { return FMath::FloorToInt(Attributes.GetMovement().GetCurrentValue()); }
};
