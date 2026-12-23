# FPS_NetWork0 (FPS_GAS)

> 基于 **Unreal Engine 5.8**、**Gameplay Ability System (GAS)** 与 **SteamSockets** 构建的多人战术第一人称射击游戏。

> **仓库说明**：本 Git 仓库采用 **「源码/配置 + 二进制资产分离」** 管理模式——Git 仅托管 C++ 源码、插件源码、配置与文档，不包含 `Content/`、`Binaries/`、`Intermediate/`、`Saved/` 等大型二进制资产（由 Diversion 单独管理）。

---

## 一、核心特性

- **GAS 战斗与技能框架**
  - 原生 GameplayTags 管理能力、冷却、状态、SetByCaller 伤害与 GameplayCue（详见 [ShooterGameplayTags.h](Source/FPS_NetWork0/Public/Tags/ShooterGameplayTags.h)）。
  - 服务端权威执行技能与伤害结算，客户端同步属性、状态与音画表现。
- **武器与伤害机制**
  - 每名玩家初始拥有 **150 生命值**，初始配备 **手枪** 与 **步枪**。
  - 地图中设有旋转枪械模型，用于补充 **步枪弹药**。

  | 武器 | 单发伤害 | 后续伤害 |
  | --- | --- | --- |
  | 手枪（Pistol） | 100 | 无 |
  | 步枪（Rifle） | 15 | 命中后 5 秒内每 0.5 秒扣 3 点（燃烧 DoT，共 30 点） |

- **5 个战术技能**

  | 按键 | 技能 | 类名 | 冷却 | 主要效果 |
  | --- | --- | --- | --- | --- |
  | `Q` | 推进冲刺（DASH） | `UFPSAbility_Dash` | 8s | 沿当前水平移动方向高速冲刺（`1650 cm/s`，持续 `0.22s`），附带 FOV 冲击与尾迹反馈 |
  | `F` | 纳米护盾超充（SURGE） | `UFPSAbility_ShieldSurge` | 16s | 立即回复 `25` 护盾，随后 `4s` 内每 `0.5s` 回复 `5` 护盾，并净化燃烧 DoT |
  | `G` | 战术烟雾弹（SMOKE） | `UFPSAbility_Smoke` | 15s* | 抛投可弹跳烟雾弹（`AFPSmokeCube`），展开后生成 Niagara 烟雾云与烟内雾效后处理 |
  | `C` | 脉冲震荡雷（EMP） | `UFPSAbility_EMP` | 14s | 抛投弹跳 EMP 雷（`AFPSEMPGrenade`），`6m` 范围内造成 `50` 破盾伤害并减速 `2.5s` |
  | `X` | 战术声呐扫描（SCAN） | `UFPSAbility_TacticalScan` | 18s | 释放 `20m` 扩散扫描球波，仅向施放者客户端下发敌方透视轮廓高亮 `4s`（反制烟雾与掩体） |

  > *注：`UFPSAbility_Smoke` 的冷却由蓝图 `GE_SmokeCooldown` 配置（默认推荐 15s）；其余 4 个技能为原生 C++ `UGameplayEffect` 冷却类。*

- **科幻战术 HUD**
  - 程序化构建的零遮挡 HUD（`UFPSTacticalHUDWidget`）：底部 5 槽位技能冷却栏、动态命中/破盾/爆头/击杀反馈准星、状态胶囊条、低血量径向红边渐晕、扫描目标提示与赛事通知横幅。
- **Steam P2P 多人联机**
  - 集成 `MultiplayerSessions` 插件、`OnlineSubsystemSteam` 与 `SteamSockets` 传输驱动（开发测试 `SteamDevAppId=480`）。
- **账号档案与历史战绩持久化**
  - `UFPSPlayerSaveGame` 支持按 `SteamID64`（Steam 模式）或 `LOCAL_<规范化名称>`（离线/编辑器模式）分槽保存呼号、单场最高击杀、最高连杀、胜场、总击杀与总场次，并在大厅 `GetHistoryData` 面板中实时同步。

---

## 二、按键操作

| 按键 | 功能 |
| --- | --- |
| 鼠标左键 | 开火 |
| 鼠标右键 | 瞄准 |
| `E` | 切换枪械 |
| `R` | 换弹 |
| `Space` | 跳跃 |
| `Q` | 推进冲刺（DASH） |
| `F` | 纳米护盾超充（SURGE） |
| `G` | 战术烟雾弹（SMOKE） |
| `C` | 脉冲震荡雷（EMP） |
| `X` | 战术声呐扫描（SCAN） |
| `Enter` | 房主开始游戏（2 名及以上玩家加入后） |

> 注：实际输入映射以项目资产 `IMC_FPS`（Enhanced Input）为准。

---

## 三、联机准备与大厅 UI 说明

### 准备步骤

1. 启动并登录 **Steam**。
2. 打开 Steam「设置 → 下载」，将所有联机玩家的**下载地区（Region）**调整为一致。
3. 至少 2 名玩家进入大厅后，由**房主**按下 `Enter` 键开始对局。

### 大厅界面说明

- **Host / Join**：选择作为房主创建房间（`Host`）或作为客户端搜索加入房间（`Join`）。
- **Number of Players**：房主可设置房间人数上限（默认为 `4`，输入非数字无效）。
- **MatchType（房间标签）**：提供 `Capture the Flag`、`Free For All`、`Teams` 三个选项。
  - 三者在玩法规则上完全对等，仅用于联机配对筛选。
  - **房主与客户端必须勾选相同类型**，否则将无法互相搜索或加入房间。
- **Quit**：右上角退出游戏。

---

## 四、技术栈与项目结构

- **引擎版本**：Unreal Engine 5.8（DX12 / SM6，默认地图 `/Game/Maps/Lobby`，战斗地图 `/Game/Maps/BattleMap`）
- **核心模块 / 插件**：`GameplayAbilities`、`GameplayTags`、`GameplayTasks`、`EnhancedInput`、`Niagara`、`CommonUI`、`UMG`/`Slate`、`OnlineSubsystemSteam`、`SteamSockets`、`MultiplayerSessions`

```text
.
├── FPS_NetWork0.uproject                 # UE 工程描述文件（UE 5.8）
├── Config/                               # 引擎、游戏、输入与 GameplayCue 路径配置
├── Plugins/
│   └── MultiplayerSessions/              # Steam 在线会话管理插件（仅源码与 .uplugin）
├── Source/
│   ├── FPS_NetWork0.Target.cs
│   ├── FPS_NetWork0Editor.Target.cs
│   └── FPS_NetWork0/
│       ├── FPS_NetWork0.Build.cs
│       ├── Public/
│       │   ├── AbilitySystem/            # ASC、AttributeSet、5 个战术技能、冷却/效果、烟雾弹/EMP/扫描 Actor
│       │   ├── Character/                # 角色类（AFPSCharacter）
│       │   ├── Combat/                   # 战斗与击杀统计组件
│       │   ├── Data/                     # 武器数据、特殊击杀数据、SaveGame 玩家档案
│       │   ├── Game/                     # GameInstance / GameMode / GameState
│       │   ├── Health/                   # 生命值组件
│       │   ├── Player/                   # PlayerController / PlayerState
│       │   ├── Tags/                     # 原生 GameplayTags 定义
│       │   ├── UI/                       # 科幻战术 HUD、排行榜、准星、大厅战绩面板等
│       │   └── Weapon/                   # 武器基类
│       └── Private/                      # 对应实现文件
├── .gitignore                            # 仅跟踪源码与配置
└── .dvignore                             # Diversion 忽略规则
```

### 关键配置提示

- [Config/DefaultEngine.ini](Config/DefaultEngine.ini)：配置 `DefaultPlatformService=Steam`、`SteamDevAppId=480`，并使用 `SteamSocketsNetDriver`（回退 `IpNetDriver`）。
- [Config/DefaultGame.ini](Config/DefaultGame.ini)：显式配置 `+GameplayCueNotifyPaths=/Game/FPS_NetWork0/AbilitySystem/Cue`，所有 GameplayCue 资产需放在该目录下。

---

## 五、本地编译与运行

由于本仓库不包含 `Content/` 等二进制资产，仅克隆 Git 仓库无法直接启动可玩版本：

1. **源码阅读 / 修改**：直接克隆本仓库即可查看和编辑全部 C++ 源码、插件代码与配置文件。
2. **完整运行 / 打包**：需同步获取项目配套的 `Content/` 等资产（由 Diversion 仓库管理），然后：
   1. 安装 **Unreal Engine 5.8** 与对应版本的 Visual Studio / C++ 工具链。
   2. 右键 `FPS_NetWork0.uproject` → **Generate Visual Studio project files**。
   3. 编译 `FPS_NetWork0Editor`（Development Editor）后启动编辑器。
