#pragma once

#include "CoreMinimal.h"

/** 临时用于验证移动系统的单位数据；位置由 Board 维护。 */
struct WARCHESS_API FUnit
{
    // 本场战斗内唯一且不复用的单位实例 ID；有效值为非负数。
    int32 UnitID = INDEX_NONE;

    // 所属队伍；INDEX_NONE 表示尚未设置。
    int32 TeamID = INDEX_NONE;

    // 当前剩余移动力；有效值为非负整数。
    int32 MovePoint = 0;
};
