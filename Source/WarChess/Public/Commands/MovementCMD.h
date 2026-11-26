#pragma once

#include "CoreMinimal.h"
#include "Grid/HexCoord.h"

class UBoard;
struct FUnit;

/** 普通 C++ 移动命令；同步提交一次位置与单位朝向变化。 */
class WARCHESS_API FMovementCMD
{
public:
    /**
     * 游戏线程同步执行。单位必须已在 Board 上，目标必须存在且为空。
     * 成功时由源格到目标格计算朝向并立即写入 Unit.FacingDirection。
     * 起终点相同或其他结构校验失败时返回 false，占位和朝向均不变。
     * 不检查邻接、地形通行资格，不寻路、不扣移动力、不播放动画。
     * 玩法资格、资源消耗及路径逐格调度由调用方负责。
     */
    static bool MoveTo(
        UBoard& Board,
        FUnit& Unit,
        const FHexCoord& TargetCell
    );
};
