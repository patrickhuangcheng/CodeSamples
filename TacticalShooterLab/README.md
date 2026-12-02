# Tactical Shooter Lab

这是我用 Unreal Engine 5 和 C++ 开发的第三人称射击原型。这里选了三组源码节选。编译和运行依赖原工程的角色、关卡、资源和模块配置，附带的录像可以直接查看。

## GAS 破盾

施法玩家按下技能时应该立刻看到起手。另一名玩家看到的无人机护盾，以及技能最终能否进入冷却，由专用服务器确认。

从 [ActivateAbility](ShieldPulse/StationShieldPulseAbility.cpp#L50) 看目标资格、技能提交和护盾抑制效果，再读同文件的 [本地预测](ShieldPulse/StationShieldPulseAbility.cpp#L100) 和 [服务端复检](ShieldPulse/StationShieldPulseAbility.cpp#L119)。[自动化用例](ShieldPulse/Tests/StationShieldPulseTests.cpp) 覆盖换目标后的冷却、技能与自然破盾窗口重叠，以及两个窗口恰在同一帧交接。

[双客户端对照 · 40 秒](Media/ShieldPulse.mp4) 展示同一架无人机在施法者和观察者两端的状态。后一半演示目标在请求传输期间失效后，施法端如何撤回预测冷却。

## 掩体转移

角色从高墙冲向矮隔板，转身后还能沿反向路线返回。路线有可选折点，终点需要有可贴靠的墙面。

从 [CheckRoute](CoverTransfer/CoverTransferQuery.cpp#L149) 开始。它按顺序检查起点、折点和终点之间的路段，再检查角色贴到墙面的最后一小段。[CheckLeg](CoverTransfer/CoverTransferQuery.cpp#L104) 用胶囊扫掠找障碍，沿途向下采样找缺失或过陡的地面。调用方可以通过 [FTransferCheck](CoverTransfer/CoverTransferQuery.h) 读到失败路段、位置和命中物体。

[掩体往返实机 · 9.6 秒](Media/CoverTransferRoundTrip.mp4)

## 联网步枪

玩家瞄准的是屏幕上已经显示的无人机。开火请求携带射击序号和目标帧，服务端可以重建当时的碰撞盒，同时复检枪口与场景遮挡。

从 [ServerRequestShot](NetworkRifle/StationNetRifleComponent.cpp#L172) 看重复或乱序请求的处理，再读 [ProcessShot](NetworkRifle/StationNetRifleComponent.cpp#L115) 的帧有效期、碰撞盒求交与护盾判定。[几何测试](NetworkRifle/Tests/StationRifleRewindGeometryTests.cpp) 单独验证旋转碰撞盒。[射击反馈实机 · 5 秒](Media/RifleFeedback.mp4) 展示玩家打中护盾时看到的反馈。
