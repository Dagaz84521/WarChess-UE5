# 数值属性命令（FAttributeCMD）实现记录

> 状态：已实现（TDD 驱动落地）。属性定义见 [ADR-012：角色属性确认](../../Architecture/Decisions/ADR-012-属性确认.md)，修饰器公式沿用 [ADR-003](../../Architecture/Decisions/ADR-003-Buff改变Attribute的方式.md)。

## 职责与边界

代码：[AttributeCMD.h](../../../Source/WarChess/Public/Commands/AttributeCMD.h)、[AttributeCMD.cpp](../../../Source/WarChess/Private/Commands/AttributeCMD.cpp)。

`FAttributeCMD` 是无状态的普通 C++ 静态命令类，在游戏线程同步修改有效单位（`Unit.UnitID >= 0`）数值型属性的 Modifier：

- **仅作用于 `FNumericAttribute`**：覆盖当前规则的 7 项数值属性（`Attack`、`Defense`、`CritChance`、`BlockChance`、`DodgeChance`、`HitChance`、`CounterChance`）。
- **不修改 `BaseValue`**：基础值视为战斗外养成数据，战斗内只通过增删 Modifier 改变生效值。
- **明确拒绝资源型属性**：传入 `WarChessAttributeIds::Health` 或 `WarChessAttributeIds::Movement` 一律失败并返回无副作用；血量与移动额度（及资源上限变更策略）留待后续专门的 CMD 控制。
- **纯同步状态提交**：当前暂不接入 Hook、事件通知或表现调度，与 [FMovementCMD](MovementCMD实现.md) 保持一致定位。

## 接口

```cpp
class WARCHESS_API FAttributeCMD
{
public:
    static FGuid AddModifier(
        FUnit& Unit,
        FName AttributeId,
        EAttributeModifierType Type,
        double Amount
    );

    static bool RemoveModifier(
        FUnit& Unit,
        FName AttributeId,
        const FGuid& Handle
    );
};
```

- `AddModifier`：单位无效（`Unit.UnitID < 0`）、属性非数值型或未注册、参数非有限值、枚举非法或计算溢出时返回无效 `FGuid()`，单位状态保持不变；`Amount == 0.0` 允许添加并返回有效 Handle。
- `RemoveModifier`：Handle 无效、单位无效、属性非数值型或未注册、Handle 不存在或移除导致重算溢出时返回 `false`，原状态和既有 Modifier 保持不变。
- `FUnit::Attributes` 为值语义；快照拷贝会保留快照中的 Modifier Handle，且快照与原单位之间增删相互隔离。

## 用法示例

```cpp
const FGuid BuffHandle = FAttributeCMD::AddModifier(
    Unit,
    WarChessAttributeIds::Attack,
    EAttributeModifierType::Percent,
    0.25
);

if (BuffHandle.IsValid())
{
    FAttributeCMD::RemoveModifier(Unit, WarChessAttributeIds::Attack, BuffHandle);
}
```

## 验证

测试：[AttributeCMDTests.cpp](../../../Source/WarChess/Private/Tests/AttributeCMDTests.cpp)。

- `WarChess.AttributeCMD.ModifyNumericAttributes`：7 项数值属性全覆盖、Flat/Percent 混合叠加与乱序移除、零值修正、上下限裁剪与恢复、全程断言 `BaseValue` 及其他属性/资源/朝向不变。
- `WarChess.AttributeCMD.RejectResourceAndInvalidIds`：拒绝 `Health`、`Movement`（含真实存在的资源上限 Handle）、`NAME_None` 与未注册 ID，且不误伤资源上限或其他 Modifier。
- `WarChess.AttributeCMD.HandleIsolationAndInvariants`：无效/未知 Handle、跨属性误删、跨单位误删（含独立模板拷贝）、带活 Modifier 的值语义快照隔离、重复移除幂等失败。
- `WarChess.AttributeCMD.InvalidInputsAndUnitValidation`：`INDEX_NONE` 与负数 `UnitID` 拦截（含拒绝移除已有活 Handle）、`NaN`/`±Inf`/非法枚举拒绝、添加溢出与移除溢出事务性回滚保护。

实际运行结果（2026-11-25）：UE 5.4 `WarChessEditor Win64 Development` 编译通过；4 项自动化测试先在空实现下确认 4/4 红灯，补全实现后 4/4 全部通过（0 错误、0 警告）。本机报告：`Saved/Automation/AttributeCMD/index.json`，日志：`Saved/Logs/AttributeCMD-Tests.log`。

[返回实现记录](../README.md) · [单位属性实现](../Attribute/单位属性实现.md) · [MovementCMD 实现](MovementCMD实现.md)
