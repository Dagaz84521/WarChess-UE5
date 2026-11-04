#pragma once

#include "CoreMinimal.h"
#include "Grid/HexCoord.h"

class UBoard;

/** 普通 C++ 移动命令；只提交一次从当前格子到目标格子的变化。 */
class WARCHESS_API FMovementCMD
{
public:
    /**
     * 游戏线程同步执行。单位必须已在 Board 上，目标必须存在且为空。
     * 起终点相同或其他结构校验失败时返回 false，不改占位。
     * 不检查邻接、地形通行资格，不寻路、不扣移动力、不播放动画。
     * 玩法资格、资源消耗及路径逐格调度由调用方负责。
     */
    static bool MoveTo(
        UBoard& Board,
        int32 UnitID,
        const FHexCoord& TargetCell
    );
};
