# 伤害计算器（FDamageCalculator）实现记录

> 状态：已实现（TDD 驱动落地；5/5 新增测试与 4/4 `DamageCMD` 回归测试全部通过）
>
> 关联文档：[ADR-005：伤害结算流程](../../Architecture/Decisions/ADR-005-伤害结算流程.md) · [ADR-012：角色属性确认](../../Architecture/Decisions/ADR-012-属性确认.md) · [ADR-013：伤害计算与施加分离](../../Architecture/Decisions/ADR-013-伤害计算与施加分离.md) · [伤害结算系统](../../Architecture/Subsystems/伤害结算系统.md) · [DamageCMD.h](../../../Source/WarChess/Public/Commands/DamageCMD.h)

---

## 1. 模块定位与文件规划

- **核心类型名**：`FDamageCalculator`
- **实现形态**：普通 C++ 无状态静态类（`WARCHESS_API`，不继承 `UObject`，与 `FDamageCMD`、`FAttributeCMD`、`FPathFinding` 保持一致）。
- **源码与测试路径**：
  - 头文件：`Source/WarChess/Public/Damage/DamageCalculator.h`
  - 源文件：`Source/WarChess/Private/Damage/DamageCalculator.cpp`
  - 自动化测试：`Source/WarChess/Private/Tests/DamageCalculatorTests.cpp`

---

## 2. 职责边界与范围

### 2.1 本次范围（In Scope）

- 承接 [ADR-013](../../Architecture/Decisions/ADR-013-伤害计算与施加分离.md) 的**伤害计算层**职责：只读 `FUnit` 属性与 ID，**绝不修改**任何单位状态。
- 本版**仅实现直接伤害（`Direct`）**的公式与判定计算部分，按 [ADR-005](../../Architecture/Decisions/ADR-005-伤害结算流程.md) 的三段边界提供可独立调用的纯函数（`RollCrit` → `RollBlock` → `Evaluate`），并提供无 Hook 场景的一键组合入口 `Calculate`，以便后续接入 `BeforeCrit / AfterCrit / BeforeBlock / AfterBlock / BeforeCalc` 时无需重写计算器即可中途修改参数或追加条件因子（如“背刺暴击伤害 +50%”）。
- 产出可直接传入 `FDamageCMD::Apply` 的 `FDamageApplication`，以及判定与数值明细 `FDamageCalcResult`。

### 2.2 明确不做（Non-Goals）

- **不做百分比伤害（`PercentMaxHealth`）与固定伤害（`Fixed`）**（留待后续按需扩展，不在本版引入冗余枚举与未用字段）。
- 不修改目标生命值、不计算溢出、不判定死亡（归 `FDamageCMD`）。
- 不实现期望预览函数 `CalculateExpected`（留待 UI 预览 / AI 评估阶段按需补充）。
- 不做命中判定与多段循环（按 ADR-005 归技能层）。
- 不接入 Hook 派发、Buff 回调、反应队列、吸血、反伤、毒疗替换或护盾。
- 不修改现有 `FWarChessAttributeSet` 属性集（沿用 ADR-012 九项属性）。

---

## 3. 直接伤害公式与数值规则

### 3.1 基础公式（ADR-005）

$$
\text{RawAmount} = \text{Power} \times \frac{\max(0, \text{Attack})}{\max(1, \text{Defense})} \times \prod \text{Modifier}
$$

- **攻防来源**：本版固定读取 `Source.Attributes.GetAttack().GetValue()` 与 `Target.Attributes.GetDefense().GetValue()`。
- **攻防下限保护**：`EffectiveAttack = FMath::Max(0.0, Attack)`，`EffectiveDefense = FMath::Max(1.0, Defense)`（避免负攻击与除零）。
- **来源要求**：必须提供有效来源单位（`Source.UnitID >= 0`），否则返回 `InvalidSource`。
- **修正因子乘算顺序**（ADR-005 规则 4）：
  1. 暴击倍率：`CritResult.bCrit` 为 `true` 时乘以 `Request.CritMultiplier`（默认 `1.5`）。
  2. 格挡倍率：`BlockResult.bBlocked && !BlockResult.bCompleteBlock` 时乘以 `Request.BlockMultiplier`（默认 `0.5`）。
  3. 位置修正倍率：`Request.PositionMultiplier`（默认 `1.0`，由外部棋盘/战斗层传入）。
  4. 独立增伤/减伤列表：按顺序逐项乘以 `Request.IndependentModifiers` 中每个元素（例如两个 `0.9` 得到 `0.81`）。
  - 注：属性克制暂缓，本版不额外引入字段。
  - 所有倍率与独立因子必须为**有限正数（`> 0.0`）**；出现 `<= 0.0` 或 `NaN` / `±Inf` 一律返回 `InvalidRequest`（遵循 ADR-005 规则 7：禁止用 0 因子表达免疫）。

### 3.2 取整、最低 1 点保护、零输入与溢出保护

- **浮点与取整**：全程使用 `double` 计算，末尾执行一次向下取整 `FMath::FloorToDouble(RawAmount)`。
- **否定与最低 1 点规则**（衔接 ADR-005 规则 6、规则 7 与 `FDamageCMD::Apply` 契约）：
  1. **显式否定**（`Request.bNegated == true`）：不触发最低 1 点，输出 `Application.Amount = 0, Application.bNegated = true`，`NegateReason = ExplicitNegated`。
  2. **完全格挡**（`BlockResult.bCompleteBlock == true`）：不触发最低 1 点，输出 `Application.Amount = 0, Application.bNegated = true`，`NegateReason = CompleteBlock`。
  3. **零输入**（`Power == 0.0` 或 `EffectiveAttack == 0.0`）：不触发最低 1 点，输出 `Application.Amount = 0, Application.bNegated = true`，`NegateReason = ZeroInput`。
     - 说明：按 ADR-005 规则 7 与 `FDamageCMD::Apply` 既有校验（`!bNegated && Amount == 0` 视为 `InvalidAmount`），所有最终伤害为 `0` 的合法结果必须设置 `Application.bNegated = true`，调用方通过 `NegateReason` 区分零输入、完全格挡与显式免疫。
  4. **非否定有效伤害（最低 1 点保护）**：上述 1～3 均未触发时，若 `Floor(RawAmount) < 1.0`，则保护取 `1`；否则取 `static_cast<int32>(Floor(RawAmount))`，输出 `Application.bNegated = false`，`NegateReason = None`。
- **非有限值与整数溢出保护**：
  - 任一计算中间值或最终 `RawAmount` 非有限（`NaN` / `±Inf`），或取整后大于 `static_cast<double>(MAX_int32)`，返回 `EDamageCalcStatus::NumericOverflow` 并重置 `OutResult`。

---

## 4. 暴击、格挡与随机数契约

### 4.1 概率与强制/免疫优先级

- **最终暴击率**：`EffectiveCritChance = FMath::Clamp(Source.Attributes.GetCritChance().GetValue() + Params.ChanceOffset, 0.0, 1.0)`。
- **最终格挡率**：`EffectiveBlockChance = FMath::Clamp(Target.Attributes.GetBlockChance().GetValue() + Params.ChanceOffset, 0.0, 1.0)`。
- **优先级**（ADR-005 规则 3，免疫优先于强制）：
  - 暴击：`bCannotCrit` 为 `true` → `bCrit = false`；否则 `bForcedCrit` 为 `true` → `bCrit = true`；否则 `bCrit = (Roll < EffectiveCritChance)`。
  - 格挡：`bCannotBlock` 为 `true` → `bBlocked = false`；否则 `bForcedBlock` 为 `true` → `bBlocked = true`；否则 `bBlocked = (Roll < EffectiveBlockChance)`。
  - 完全格挡：`OutResult.bCompleteBlock = OutResult.bBlocked && Params.bCompleteBlock`。

### 4.2 随机数契约与确定性

- **随机源**：使用 UE 原生 `FRandomStream& RandomStream`，每次取样调用 `static_cast<double>(RandomStream.GetFraction())`，范围为半开区间 `[0.0, 1.0)`。
- **判定条件**：`Roll < EffectiveChance`，保证概率 `0.0` 永不触发、概率 `1.0` 必定触发。
- **固定消耗策略**（ADR-005 规则 8）：
  - `RollCrit` 校验通过后，**固定消耗 1 次** `RandomStream.GetFraction()`（即使 `bCannotCrit`、`bForcedCrit` 或概率为 `0`/`1`），并将采样值写入 `OutResult.Roll`。
  - `RollBlock` 校验通过后，**固定消耗 1 次** `RandomStream.GetFraction()`（即使 `bCannotBlock`、`bForcedBlock` 或概率为 `0`/`1`），并将采样值写入 `OutResult.Roll`。
  - `Calculate` 校验通过后，严格按**先 `RollCrit`、后 `RollBlock`** 的顺序固定消耗 2 次随机数（即使 `Request.bNegated == true` 亦保持与分步编排完全一致的消耗序列）。
  - 任何前置校验失败（返回 `InvalidTarget` / `InvalidSource` / `InvalidRequest`）均**不消耗**任何随机数。

---

## 5. 公开接口与数据结构（定稿）

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Commands/DamageCMD.h"

struct FUnit;
struct FRandomStream;

/** 伤害计算与判定接口返回状态。 */
enum class EDamageCalcStatus : uint8
{
    Succeeded,
    InvalidTarget,
    InvalidSource,
    InvalidRequest,
    NumericOverflow
};

/** 伤害结果为 0（bNegated == true）时的原因分类。 */
enum class EDamageNegateReason : uint8
{
    None,
    ExplicitNegated,
    ZeroInput,
    CompleteBlock
};

/** 阶段 1：暴击判定参数（供技能及后续 BeforeCrit 修改）。 */
struct WARCHESS_API FDamageCritParams
{
    double ChanceOffset = 0.0;
    bool bForcedCrit = false;
    bool bCannotCrit = false;
};

/** 阶段 1：暴击判定结果（定稿后只读，供后续 AfterCrit 及阶段 3 读取）。 */
struct WARCHESS_API FDamageCritResult
{
    bool bCrit = false;
    double EffectiveCritChance = 0.0;
    double Roll = -1.0;
};

/** 阶段 2：格挡判定参数（供技能及后续 BeforeBlock 修改）。 */
struct WARCHESS_API FDamageBlockParams
{
    double ChanceOffset = 0.0;
    bool bForcedBlock = false;
    bool bCannotBlock = false;
    bool bCompleteBlock = false;
};

/** 阶段 2：格挡判定结果（定稿后只读，供后续 AfterBlock 及阶段 3 读取）。 */
struct WARCHESS_API FDamageBlockResult
{
    bool bBlocked = false;
    bool bCompleteBlock = false;
    double EffectiveBlockChance = 0.0;
    double Roll = -1.0;
};

/** 直接伤害计算请求；固定读取 Attack/Defense，暴击/格挡倍率由请求传入。 */
struct WARCHESS_API FDamageCalcRequest
{
    // 技能威力（必须 >= 0 且有限）
    double Power = 0.0;

    // 阶段 1 / 阶段 2 判定参数
    FDamageCritParams Crit;
    FDamageBlockParams Block;

    // 暴击与格挡倍率（ADR-012 暂未纳入单位属性，由请求提供默认值）
    double CritMultiplier = 1.5;
    double BlockMultiplier = 0.5;

    // 上游显式否定标志（如免疫/取消）
    bool bNegated = false;

    // 外部修正因子（可供后续 AfterCrit / AfterBlock / BeforeCalc 调整或追加）
    double PositionMultiplier = 1.0;
    TArray<double> IndependentModifiers;

    // 语义标签，透传至 FDamageApplication::Tags
    TArray<FName> Tags;
};

/** 阶段 3 与完整计算的输出结果。 */
struct WARCHESS_API FDamageCalcResult
{
    // 可直接传给 FDamageCMD::Apply(Target, Result.Application, ApplyResult)
    FDamageApplication Application;

    EDamageNegateReason NegateReason = EDamageNegateReason::None;
    FDamageCritResult CritResult;
    FDamageBlockResult BlockResult;
    double EffectiveAttack = 0.0;
    double EffectiveDefense = 0.0;
    double BaseAmount = 0.0;
    double ModifierProduct = 1.0;
    double RawAmount = 0.0;
};

/**
 * 普通 C++ 直接伤害计算器；对应 ADR-005 阶段 1~3 与 ADR-013 伤害计算层。
 * 纯只读计算，不修改任何 FUnit 状态，不触发 CMD 或 Hook。
 */
class WARCHESS_API FDamageCalculator
{
public:
    /** 阶段 1：执行暴击判定，校验通过后固定消耗 1 次 RandomStream。 */
    static EDamageCalcStatus RollCrit(
        const FUnit& Source,
        const FDamageCritParams& Params,
        FRandomStream& RandomStream,
        FDamageCritResult& OutResult
    );

    /** 阶段 2：执行格挡判定，校验通过后固定消耗 1 次 RandomStream。 */
    static EDamageCalcStatus RollBlock(
        const FUnit& Target,
        const FDamageBlockParams& Params,
        FRandomStream& RandomStream,
        FDamageBlockResult& OutResult
    );

    /**
     * 阶段 3：基于已定稿的暴击/格挡结果与请求参数执行公式计算、取整与最低 1 点保护。
     * 不消耗随机数，不修改任何单位状态。
     */
    static EDamageCalcStatus Evaluate(
        const FUnit& Source,
        const FUnit& Target,
        const FDamageCalcRequest& Request,
        const FDamageCritResult& CritResult,
        const FDamageBlockResult& BlockResult,
        FDamageCalcResult& OutResult
    );

    /**
     * 便捷组合入口（无 Hook 场景）：
     * 先完成全部单位与请求校验（任一失败则重置 OutResult 且 0 随机数消耗），
     * 校验通过后按顺序执行 RollCrit → RollBlock → Evaluate（固定消耗 2 次随机数）。
     */
    static EDamageCalcStatus Calculate(
        const FUnit& Source,
        const FUnit& Target,
        const FDamageCalcRequest& Request,
        FRandomStream& RandomStream,
        FDamageCalcResult& OutResult
    );
};
```

---

## 6. 校验顺序与边界条件

### 6.1 分入口校验顺序

1. **`RollCrit`**：
   - 先重置 `OutResult = {}`。
   - `Source.UnitID < 0` → `InvalidSource`（不消耗随机数）。
   - `!FMath::IsFinite(Params.ChanceOffset)` 或 `!FMath::IsFinite(Source.Attributes.GetCritChance().GetValue())` → `InvalidRequest`（不消耗随机数）。
2. **`RollBlock`**：
   - 先重置 `OutResult = {}`。
   - `Target.UnitID < 0` → `InvalidTarget`（不消耗随机数）。
   - `!FMath::IsFinite(Params.ChanceOffset)` 或 `!FMath::IsFinite(Target.Attributes.GetBlockChance().GetValue())` → `InvalidRequest`（不消耗随机数）。
3. **`Evaluate`**：
   - 先重置 `OutResult = {}`。
   - `Target.UnitID < 0` → `InvalidTarget`。
   - `Source.UnitID < 0` → `InvalidSource`。
   - 校验 `Power >= 0.0` 且有限；`CritMultiplier > 0.0`、`BlockMultiplier > 0.0`、`PositionMultiplier > 0.0` 且均有限；`IndependentModifiers` 每项 `> 0.0` 且有限；任一不满足 → `InvalidRequest`。
   - 若读取的 `Attack` / `Defense` 非有限 → `NumericOverflow`。
   - 计算完成后若中间值 / `RawAmount` 非有限，或 `Floor(RawAmount) > MAX_int32` → 重置 `OutResult` 并返回 `NumericOverflow`。
4. **`Calculate`**：
   - 先重置 `OutResult = {}`，执行上述全部前置校验（并提前校验 `Request.Crit.ChanceOffset`、`Request.Block.ChanceOffset`、`Source.CritChance`、`Target.BlockChance` 均有限）；任一失败直接返回对应错误，**0 随机数消耗**。
   - 校验通过后，依次调用 `RollCrit` → `RollBlock` → `Evaluate`。

### 6.2 边界条件矩阵

| 场景 | 预期返回状态 | `OutResult` | 随机数消耗 | 说明 |
| --- | --- | --- | --- | --- |
| `Target.UnitID < 0` | `InvalidTarget` | 重置为默认 | 0 | |
| `Source.UnitID < 0` | `InvalidSource` | 重置为默认 | 0 | |
| `Target` 当前血量 `<= 0` | `Succeeded` | 正常填充 | `Calculate` 消耗 2 次，`Evaluate` 0 次 | 死亡拦截统一由 `FDamageCMD::Apply` 负责（返回 `TargetAlreadyDead`） |
| `Power < 0` 或非有限值 | `InvalidRequest` | 重置为默认 | 0 | |
| 任一倍率或独立因子 `<= 0` 或非有限值 | `InvalidRequest` | 重置为默认 | 0 | |
| `ChanceOffset` 非有限值 | `InvalidRequest` | 重置为默认 | 0 | |
| `Request.bNegated == true` | `Succeeded` | `Amount = 0, bNegated = true, ExplicitNegated` | `Calculate` 消耗 2 次，`Evaluate` 0 次 | 保持与分步流水线一致 |
| `Evaluate` 中间值溢出或结果超 `INT32_MAX` | `NumericOverflow` | 重置为默认 | `Calculate` 仅保留前置已掷样本不回滚 | |

---

## 7. 验收算例与自动化测试规划

### 7.1 核心数值算例

直接伤害基准：`Power = 60`，`Attack = 120`，`Defense = 80`，`CritMultiplier = 1.5`，`BlockMultiplier = 0.5`：

| 编号 | 场景 | 关键输入 / 判定 | `Amount` | `bNegated` | `NegateReason` |
| --- | --- | --- | --- | --- | --- |
| C1 | 未暴击、未格挡 | `60 × 120 / 80` | `90` | `false` | `None` |
| C2 | 暴击、未格挡 | `90 × 1.5` | `135` | `false` | `None` |
| C3 | 未暴击、格挡 | `90 × 0.5` | `45` | `false` | `None` |
| C4 | 暴击、格挡 | `90 × 1.5 × 0.5 = 67.5` | `67` | `false` | `None` |
| C5 | 完全格挡 | 格挡触发 + `bCompleteBlock = true` | `0` | `true` | `CompleteBlock` |
| C6 | 防御极高（最低 1 点） | `Defense = 10000` → `0.72` | `1` | `false` | `None` |
| C7 | 零输入 | `Power = 0` 或 `Attack = 0` | `0` | `true` | `ZeroInput` |
| C8 | 显式否定 | `Request.bNegated = true` | `0` | `true` | `ExplicitNegated` |
| C9 | 分步背刺暴击增伤 | 暴击后追加独立因子 `1.5`：`90 × 1.5 × 1.5 = 202.5` | `202` | `false` | `None` |

### 7.2 自动化测试分组（TDD）

1. `WarChess.DamageCalculator.DirectFormulasAndModifiers`：验证 C1～C8、攻防下限裁剪（`Attack < 0` 视作 `0`、`Defense < 1` 视作 `1`）、位置修正与多独立因子乘算（如 `0.9 × 0.9 = 0.81`）、`Evaluate` 与 `Calculate` 双路径一致性、绝不修改 `Source`/`Target` 任何字段。
2. `WarChess.DamageCalculator.CritBlockAndDeterminism`：独立测试 `RollCrit` / `RollBlock` 与组合 `Calculate`——概率 `[0, 1]` 截断、`ChanceOffset` 正负叠加、强制与免疫冲突（免疫优先）、完全格挡标记、同种子可复现、极端概率/强制/免疫下固定消耗次数验证。
3. `WarChess.DamageCalculator.StagedIntervention`：验证 C9 分步编排——`RollCrit` → 条件满足后修改 `IndependentModifiers` / `CritMultiplier` → `RollBlock` → `Evaluate`，确认中间介入准确生效且单向流动。
4. `WarChess.DamageCalculator.InvalidInputsAndOverflow`：全量覆盖第 6.2 节异常输入、脏 `OutResult` 失败重置、校验失败 0 随机数消耗、极大值与 `NaN`/`±Inf` 溢出保护。
5. `WarChess.DamageCalculator.PipelineWithDamageCMD`：端到端串联 `FDamageCalculator` → `FDamageCMD::Apply`（正常扣血、击杀与溢出、完全格挡否定、零输入否定、显式否定、已死亡目标被 `FDamageCMD` 返回 `TargetAlreadyDead`、标签与来源 ID 透传）。

---

## 8. 验证结果

代码：[DamageCalculator.h](../../../Source/WarChess/Public/Damage/DamageCalculator.h)、[DamageCalculator.cpp](../../../Source/WarChess/Private/Damage/DamageCalculator.cpp)；测试：[DamageCalculatorTests.cpp](../../../Source/WarChess/Private/Tests/DamageCalculatorTests.cpp)。

实际运行结果（2026-11-30）：

- **红灯阶段**：UE 5.4 `WarChessEditor Win64 Development` 桩实现编译通过（0 错误、0 警告）；运行 `WarChess.DamageCalculator`，5/5 项全部确认红灯（`Saved/Automation/DamageCalculator-Red/index.json`）。
- **绿灯与回归阶段**：补全正式实现后编译通过（0 错误、0 警告）；运行 `WarChess.DamageCalculator+WarChess.DamageCMD`，9/9 项全部通过（5 项 `DamageCalculator` + 4 项 `DamageCMD`，0 错误、0 警告，总耗时 `0.095s`）。
- 本机报告：`Saved/Automation/DamageCalculator/index.json`，日志：`Saved/Logs/DamageCalculator-Tests.log`。

[返回实现记录](../README.md) · [单位属性实现](../Attribute/单位属性实现.md) · [AttributeCMD 实现](../Commands/AttributeCMD实现.md)
