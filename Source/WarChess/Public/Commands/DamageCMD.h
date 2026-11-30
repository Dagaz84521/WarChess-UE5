#pragma once

#include "CoreMinimal.h"

struct FUnit;

/** 伤害施加结果状态；区分真实扣血、被否定与输入/目标校验失败。 */
enum class EDamageApplyStatus : uint8
{
    Applied,
    Negated,
    InvalidTarget,
    TargetAlreadyDead,
    InvalidSource,
    InvalidAmount
};

/**
 * 上游伤害计算层产出的待施加伤害信息，不包含计算过程或随机状态。
 * 保留来源、否定标志与语义标签，避免施加层退化为仅接收整数的改血接口。
 */
struct WARCHESS_API FDamageApplication
{
    // 伤害来源单位 ID；INDEX_NONE 表示无单位来源（如环境伤害），小于 INDEX_NONE 视为非法。
    int32 SourceUnitId = INDEX_NONE;

    // 上游已向下取整的非负整数伤害量；未否定（bNegated == false）时必须大于 0。
    int32 Amount = 0;

    // 免疫、完全格挡或替换取消等否定标志；为 true 时跳过扣血，不触发受伤。
    bool bNegated = false;

    // 来源或效果语义标签（如 Poison、Burn、Counter），供后续 Hook 过滤。
    TArray<FName> Tags;
};

/** 一次伤害施加的事实结果，供调用方及后续 Hook / 表现层消费。 */
struct WARCHESS_API FDamageApplyResult
{
    bool bNegated = false;
    double PreviousHealth = 0.0;
    double RemainingHealth = 0.0;
    double AppliedAmount = 0.0;
    double Overkill = 0.0;
    bool bKilled = false;
};

/**
 * 普通 C++ 伤害施加命令；对应 ADR-005 第 4 阶段（施加）与 ADR-013。
 * 只承担唯一扣血出口职责，不负责上游伤害计算，也不直接链式触发其他 CMD。
 */
class WARCHESS_API FDamageCMD
{
public:
    /**
     * 游戏线程同步执行。将上游计算完成的伤害施加到目标单位的 Health 资源上。
     *
     * 校验顺序与失败语义（任一失败均重置 OutResult，不修改 Target 任何状态）：
     * 1. Target.UnitID < 0 -> InvalidTarget。
     * 2. Application.SourceUnitId < INDEX_NONE -> InvalidSource。
     * 3. Application.Amount < 0，或 (!Application.bNegated && Application.Amount == 0) -> InvalidAmount
     *    （按 ADR-005 规则 7，所有 0 伤害必须以 bNegated = true 表达）。
     * 4. Target 当前生命值 <= 0 -> TargetAlreadyDead。
     *
     * 有效执行语义：
     * - Application.bNegated 为 true 时：返回 Negated；Target 生命值不变，
     *   OutResult 记录 bNegated = true、PreviousHealth == RemainingHealth、AppliedAmount = 0、Overkill = 0、bKilled = false。
     * - 正常扣血时：返回 Applied；生命值下限裁剪到 0，OutResult 记录 PreviousHealth、RemainingHealth、
     *   AppliedAmount、Overkill（满足 AppliedAmount + Overkill == Amount），RemainingHealth == 0 时 bKilled = true。
     *
     * 不执行暴击/格挡/公式计算与最低 1 点规则，不修改棋盘占位或移除单位，
     * 不在内部触发其他 CMD；当前版本暂不接入 Hook 派发与表现调度。
     */
    static EDamageApplyStatus Apply(
        FUnit& Target,
        const FDamageApplication& Application,
        FDamageApplyResult& OutResult
    );
};
