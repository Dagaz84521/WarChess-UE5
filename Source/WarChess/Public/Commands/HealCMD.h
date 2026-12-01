#pragma once

#include "CoreMinimal.h"

struct FUnit;

/** 治疗施加结果状态；区分真实施加、被否定与输入/目标校验失败。 */
enum class EHealApplyStatus : uint8
{
    Applied,
    Negated,
    InvalidTarget,
    TargetAlreadyDead,
    InvalidSource,
    InvalidAmount
};

/**
 * 上游治疗计算层或来源效果产出的待施加治疗信息，不包含计算过程或随机状态。
 * 保留来源、否定标志与语义标签，避免施加层退化为仅接收整数的改血接口。
 */
struct WARCHESS_API FHealApplication
{
    // 治疗来源单位 ID；INDEX_NONE 表示无单位来源（如地形/环境恢复），小于 INDEX_NONE 视为非法。
    int32 SourceUnitId = INDEX_NONE;

    // 上游已取整的非负整数治疗量；未否定（bNegated == false）时必须大于 0。
    int32 Amount = 0;

    // 禁疗、免疫治疗或替换取消等否定标志；为 true 时跳过回血，不触发受治疗。
    bool bNegated = false;

    // 来源或效果语义标签（如 Lifesteal、PoisonHeal、Rest、Regen），供后续 Hook 过滤。
    TArray<FName> Tags;
};

/** 一次治疗施加的事实结果，供调用方及后续 Hook / 表现层消费。 */
struct WARCHESS_API FHealApplyResult
{
    bool bNegated = false;
    double PreviousHealth = 0.0;
    double CurrentHealth = 0.0;
    double AppliedAmount = 0.0;
    double Overheal = 0.0;
};

/**
 * 普通 C++ 治疗施加命令；与 FDamageCMD 对称。
 * 只承担唯一回血出口职责，不负责上游治疗量计算，不复活已死亡单位，也不直接链式触发其他 CMD。
 */
class WARCHESS_API FHealCMD
{
public:
    /**
     * 游戏线程同步执行。将上游计算完成的治疗施加到目标单位的 Health 资源上。
     *
     * 校验顺序与失败语义（任一失败均重置 OutResult，不修改 Target 任何状态）：
     * 1. Target.UnitID < 0 -> InvalidTarget。
     * 2. Application.SourceUnitId < INDEX_NONE -> InvalidSource。
     * 3. Application.Amount < 0，或 (!Application.bNegated && Application.Amount == 0) -> InvalidAmount
     *    （与 FDamageCMD 一致，所有 0 治疗结果必须以 bNegated = true 表达）。
     * 4. Target 当前生命值 <= 0 -> TargetAlreadyDead（治疗不复活死亡单位）。
     *
     * 有效执行语义：
     * - Application.bNegated 为 true 时：返回 Negated；Target 生命值不变，
     *   OutResult 记录 bNegated = true、PreviousHealth == CurrentHealth、AppliedAmount = 0、Overheal = 0。
     * - 正常施加治疗时：返回 Applied；生命值上限裁剪到 MaxHealth，OutResult 记录 PreviousHealth、CurrentHealth、
     *   AppliedAmount、Overheal（满足 AppliedAmount + Overheal == Amount）；
     *   目标已满血时仍返回 Applied，且 AppliedAmount = 0、Overheal = Amount。
     *
     * 不执行公式计算、倍率修正与取整，不修改 MaxHealth 或其他属性，
     * 不在内部触发其他 CMD；当前版本暂不接入 Hook 派发与表现调度。
     */
    static EHealApplyStatus Apply(
        FUnit& Target,
        const FHealApplication& Application,
        FHealApplyResult& OutResult
    );
};
