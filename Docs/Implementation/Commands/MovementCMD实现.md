# 移动命令与单位朝向

`FUnit::FacingDirection` 保存六方向逻辑朝向，默认 `Right`。它属于离散单位状态，不使用数值型 Modifier，也不增加 AttributeSet 中的属性数量。

方向定义和计算迁自 `HexagonalGridGame/Plugins/HexGridCore` 的 `EHexDirection` 与 `UHexMathLibrary::GetFacingDirection`，现位于本工程 `Grid/HexMathLibrary.h/.cpp`。保持原项目的命名、编号、轴向坐标映射与等距取向；不引入旧项目的 Actor、动画或模型角度偏移。

| 朝向 | 轴向位移 (Q, R) |
| --- | --- |
| Right | (1, 0) |
| TopRight | (1, -1) |
| TopLeft | (0, -1) |
| Left | (-1, 0) |
| BottomLeft | (-1, 1) |
| BottomRight | (0, 1) |

这些名称以棋盘局部坐标为基准，不代表旋转后世界空间或屏幕上的固定方向。

## 调用

```cpp
bool FMovementCMD::MoveTo(UBoard& Board, FUnit& Unit, const FHexCoord& TargetCell);

FUnit Unit;
Unit.UnitID = 7;
// 假设已将 ID 7 放在 Board 的 (0, 0)，且目标存在、为空。
FMovementCMD::MoveTo(Board, Unit, FHexCoord(1, -1));
// 成功后：Board 中 ID 7 位于 (1, -1)，Unit.FacingDirection 为 TopRight。
```

命令通过 Unit.UnitID 从 Board 查询真实源格，不在 Unit 中复制位置。先完成占位变更，成功后立即按源格到目标格的方向更新 FacingDirection。整个调用在游戏线程同步完成，返回成功时两者一致。

原地、目标不存在、目标被占据、单位未放置或 ID 无效都返回 false，朝向保持不变。移除了旧的 ID 参数版本，避免调用者绕过朝向更新。

沿路径逐格执行 MoveTo，每一步都会按实际分段转向。命令仍不负责寻路、移动额度扣除、地形与邻接规则、行动资格、Hook 或动画；Board.MoveUnit 继续只负责底层占位。

## 非相邻移动与数值边界

保留原命令接受非相邻目标的行为，由调用方决定移动是否合法。六方向计算对立方坐标位移取点积最大的方向；两方向平分时沿用旧项目选择下一方向的约定，BottomRight/Right 交界取 Right。

相同坐标的数学辅助函数沿用旧项目返回 Right，但原地移动命令会失败，不会把原朝向改为 Right。

坐标先提升到 int64 再求差，S 分量和点积同样使用 int64，避免完整 int32 坐标范围内的中间值溢出。方向不依赖格子世界位置或高度。

## 验证

`WarChess.MovementCMD.MoveTo`、`FailedMoves`、`Facing` 与 `WarChess.HexGrid.FacingDirection` 覆盖成功立即转向、六方向与反向、路径转弯、失败保留朝向、非相邻移动、六条平分线、零位移辅助值和 int32 极值。

本机构建日志：`Saved/Logs/Facing-Build.log`；自动化报告：`Saved/Automation/Facing`。本地调试工具只调整调用签名，其文件及 UE 入口继续保持 Git 忽略。

代码：[MovementCMD.h](../../../Source/WarChess/Public/Commands/MovementCMD.h)、[MovementCMD.cpp](../../../Source/WarChess/Private/Commands/MovementCMD.cpp)；测试：[MovementCMDTests.cpp](../../../Source/WarChess/Private/Tests/MovementCMDTests.cpp)。

[返回实现记录](../README.md) · [AttributeCMD 实现](AttributeCMD实现.md)
