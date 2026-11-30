# UE C++ 实现记录

本目录按 `Source/WarChess` 模块结构维护已落地的 UE C++ 接口、设计边界、调用示例与自动化测试证据。

| 模块 | 实现文档 | 核心类型 | 自动化测试 |
| --- | --- | --- | --- |
| Grid | [六边形网格生成](Grid/HexGridGeneration.md) | `AHexGridGenerator`、`UHexGridDataAsset`、`FHexCoord`、`UHexMathLibrary` | `WarChess.Grid.Generation`、`WarChess.HexGrid.FacingDirection` |
| Movement / Board | [Board 实现记录](Movement/Board实现.md) | `UBoard`、`FBoardCellState` | `WarChess.Board` |
| Movement / Rule | [MoveRule 实现记录](Movement/MoveRule实现.md) | `FMoveRule`、`FMoveNeighbor` | `WarChess.MoveRule` |
| Movement / Search | [PathFinding 实现记录](Movement/PathFinding实现.md) | `FPathFinding`、`FMoveRangeResult` | `WarChess.PathFinding` |
| Attribute | [单位属性实现](Attribute/单位属性实现.md) | `FNumericAttribute`、`FResourceAttribute`、`FAttributeSet`、`FWarChessAttributeSet`、`FUnit` | `WarChess.Attributes` |
| Commands | [移动命令与朝向](Commands/MovementCMD实现.md) | `FMovementCMD`、`EHexDirection` | `WarChess.MovementCMD` |
| Commands | [数值属性命令](Commands/AttributeCMD实现.md) | `FAttributeCMD` | `WarChess.AttributeCMD` |
| Damage | [伤害计算器实现](Damage/DamageCalculator实现.md) | `FDamageCalculator`、`FDamageCalcRequest`、`FDamageCalcResult` | `WarChess.DamageCalculator` |

## 历史原型记录

早期独立 TypeScript 原型的接口与验证记录已统一归档至 [Archive/Prototype](../Archive/README.md)，仅供后续在 UE C++ 落地 Buff、Skill、Damage、Hook 与回合流程时对照参考，不代表当前 UE 仓库已实现对应功能。

[返回文档入口](../README.md) · [子系统目录](../Architecture/Subsystems/README.md)
