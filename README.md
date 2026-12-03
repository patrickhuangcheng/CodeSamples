# 黄丞 · 游戏开发代码示例

[Tactical Shooter Lab](TacticalShooterLab/README.md) 是我的 UE5 第三人称射击原型。以下三个样例各附一段实机或双端演示。

| 样例 | 代码里可以看什么 | 演示 |
| --- | --- | --- |
| [GAS 破盾](TacticalShooterLab/ShieldPulse/StationShieldPulseAbility.cpp) | 施法者先看到起手反馈，专服复检目标并结算破盾 | [专服与双客户端 · 40 秒](TacticalShooterLab/Media/ShieldPulse.mp4) |
| [掩体转移](TacticalShooterLab/CoverTransfer/CoverTransferQuery.cpp) | 用角色胶囊和地面采样判断两处掩体之间能否通行 | [高墙与矮隔板往返 · 9.6 秒](TacticalShooterLab/Media/CoverTransferRoundTrip.mp4) |
| [联网步枪](TacticalShooterLab/NetworkRifle/StationNetRifleComponent.cpp) | 按客户端看到的目标帧回查碰撞盒，由服务端结算命中 | [射击反馈 · 5 秒](TacticalShooterLab/Media/RifleFeedback.mp4) |

## 早期 C++ 样例

- [WaveSpawner.cpp](WaveSpawner.cpp) 和[头文件](WaveSpawner.h)展示敌人波次的生成与状态切换。相关类、资源及 Visual Studio 工程收录在 [Salamander-Like 项目归档](Salamander-Like.zip)中。
- 三个控制台程序各自包含一个入口函数，可分别编译：[点到矩形的距离判断](PointRecTest.cpp)、[单链表节点交换](SinglyListSwap.cpp)、[双人掷骰子](RollDice.cpp)。掷骰子示例使用 Windows 控制台按键输入。
