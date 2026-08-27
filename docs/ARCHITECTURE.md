# Touch UI V2 架构

`StellarDisplay` 继承当前 xiaozhi 的 `SpiLcdDisplay`。

- `LcdDisplay::SetupUI()`：创建并保留原生 WeChat 聊天 UI。
- `StellarDisplay::BuildHomeUI()`：在其上创建星语伴侣首页层。
- 点击人物/AI 卡片：隐藏首页并调用 `Application::ToggleChatState()`。
- 收到 user/assistant 文本：确保首页隐藏，把文本交回 `LcdDisplay::SetChatMessage()`。
- `ClearChatMessages()`：清空原生聊天后恢复首页。
- board 文件只把 `new SpiLcdDisplay(...)` 换为 `new StellarDisplay(...)`。

V2 不改 LCD/Touch 初始化。
