# WarChess 战棋框架文档

## 项目简介

本项目使用 **Unreal Engine 5.4 + C++** 构建回合制战棋框架，参考《杀戮尖塔 2》的 **Hook & Model** 架构，强调内容行为内聚与规则可扩展性。采用 **Code-First** 开发方式，不以原生 GAS 作为核心战斗框架，当前以 **ADR 确定规则边界 → TDD 落地 UE C++ 模块** 的节奏推进 MVP。

多人网络同步与复杂可视化技能编辑器暂不纳入当前范围。

---

## UE C++ 当前已实现模块

实现记录按 `Source/WarChess` 目录一一对应，详见 [实现记录索引](Implementation/README.md)：

| 模块 | 源码目录 | 实现文档 | 自动化测试前缀 |
| --- | --- | --- | --- |
| 六边形网格生成 | `Public/Grid` · `Private/Grid` | [HexGridGeneration](Implementation/Grid/HexGridGeneration.md) | `WarChess.Grid.Generation` · `WarChess.HexGrid.FacingDirection` |
| 棋盘与占位 | `Public/Board` · `Private/Board` | [Board 实现](Implementation/Movement/Board实现.md) | `WarChess.Board` |
| 移动规则与寻路 | `Public/Movement` · `Private/Movement` | [MoveRule 实现](Implementation/Movement/MoveRule实现.md) · [PathFinding 实现](Implementation/Movement/PathFinding实现.md) | `WarChess.MoveRule` · `WarChess.PathFinding` |
| 单位与属性系统 | `Public/Unit` · `Public/Attribute` | [单位属性实现](Implementation/Attribute/单位属性实现.md) | `WarChess.Attributes` |
| 战斗命令（CMD） | `Public/Commands` · `Private/Commands` | [MovementCMD 实现](Implementation/Commands/MovementCMD实现.md) · [AttributeCMD 实现](Implementation/Commands/AttributeCMD实现.md) | `WarChess.MovementCMD` · `WarChess.AttributeCMD` |

---

## 架构决策记录（ADR）

新增或修订架构决策前请先阅读 [ADR 编写规范](Architecture/Decisions/ADR编写规范.md)。

| 编号 | 决策主题 | 状态 |
| --- | --- | --- |
| [ADR-001](Architecture/Decisions/ADR-001-选择Hook与Model架构.md) | 选择 Hook 与 Model 架构 | 已确定 |
| [ADR-002](Architecture/Decisions/ADR-002-采用Code-First开发方式.md) | 采用 Code-First 开发方式 | 已确定 |
| [ADR-003](Architecture/Decisions/ADR-003-Buff改变Attribute的方式.md) | Buff 改变 Attribute 的方式 | 已确定 |
| [ADR-004](Architecture/Decisions/ADR-004-战斗流程中的Hook.md) | 战斗流程中的 Hook | 草案 |
| [ADR-005](Architecture/Decisions/ADR-005-伤害结算流程.md) | 伤害结算流程 | 已确定 |
| [ADR-006](Architecture/Decisions/ADR-006-Hook统一派发与Model自主判断.md) | Hook 统一派发与 Model 自主判断 | 已确定 |
| [ADR-007](Architecture/Decisions/ADR-007-移动系统与寻路算法解耦.md) | 移动系统与寻路算法解耦 | 已确定 |
| [ADR-008](Architecture/Decisions/ADR-008-Board对象与静态动态数据分离.md) | Board 对象与静态动态数据分离 | 已确定 |
| [ADR-009](Architecture/Decisions/ADR-009-MVP单位费用移动采用BFS.md) | MVP 单位费用移动采用 BFS | 已被 ADR-010 替代 |
| [ADR-010](Architecture/Decisions/ADR-010-寻路算法确定.md) | 寻路算法确定（预算桶式 Dijkstra） | 已确定 |
| [ADR-011](Architecture/Decisions/ADR-011-反击流程.md) | 反击作为战斗的流程 | 已确定 |
| [ADR-012](Architecture/Decisions/ADR-012-属性确认.md) | 角色属性确认（九项核心属性与资源划分） | 已确定 |
| [ADR-013](Architecture/Decisions/ADR-013-伤害计算与施加分离.md) | 伤害计算与施加分离 | 已确定 |

---

## 完整目录导航

- **玩法规则（Rules）**
  - [基础战斗规则（草案）](Rules/基础战斗规则.md) · [规则填写模板](Rules/基础战斗规则模板.md)
- **总体架构（Architecture）**
  - [总体架构设计](Architecture/总体架构设计.md)
  - 业务子系统（[目录](Architecture/Subsystems/README.md)）：[单位系统](Architecture/Subsystems/单位系统.md) · [伤害结算系统](Architecture/Subsystems/伤害结算系统.md) · [战斗流程系统](Architecture/Subsystems/战斗流程系统.md) · [棋盘与移动系统](Architecture/Subsystems/棋盘与移动系统.md)
  - 公共机制（[目录](Architecture/Mechanisms/README.md)）：[Model 机制](Architecture/Mechanisms/Model机制.md) · [Hook 派发机制](Architecture/Mechanisms/Hook派发机制.md) · [Command 执行机制](Architecture/Mechanisms/Command执行机制.md)
  - 引擎集成（[目录](Architecture/Integration/README.md)）：[UE 集成与表现调度](Architecture/Integration/UE集成与表现调度.md)
  - 架构图（[目录](Architecture/Diagrams/README.md)）：[移动架构交互图](Architecture/Diagrams/movement-architecture.html)
- **UE C++ 实现记录（Implementation）**
  - [实现记录总索引](Implementation/README.md)
- **内容扩展案例（Examples）**
  - [01 实现一个火球术](Examples/01-实现一个火球术.md) · [02 实现一个燃烧 Buff](Examples/02-实现一个燃烧Buff.md) · [03 扩展一种地形规则](Examples/03-扩展一种地形规则.md)
- **历史归档（Archive）**
  - [归档说明](Archive/README.md)（早期 TypeScript 原型文档、方格移动原型、迁移清单与 ADR 历史讨论版，仅供参考，不代表当前 UE C++ 状态）

---

## 文档状态与维护约定

| 状态 | 含义 |
| --- | --- |
| 草案 | 尚在讨论，允许进行结构性修改。 |
| 已确定 | 设计方向或规则边界已确定，但不代表 UE C++ 代码已全部实现。 |
| 已实现 | UE C++ 代码与自动化测试均已落地，且文档与当前代码一致。 |

- **分工清晰**：`Decisions/` 记“为什么这样选”（遵守 [ADR 编写规范](Architecture/Decisions/ADR编写规范.md)）；`Rules/` 记默认玩法规则；`Architecture/` 记子系统与公共机制边界；`Implementation/` 记已落地的 UE C++ 接口、约束与测试验证；`Archive/` 保留历史原型与讨论稿。
- **不混写现状与计划**：事实、已确定决策与 `TODO` 分开标注；不在正文里保留指向外部不存在仓库的死链。
- **TDD 同步更新**：新模块通过自动化测试落地后，在 `Implementation/` 对应模块下补充实现文档并更新本页索引。
