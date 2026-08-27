# V2 构建前自动检查

`scripts/apply_mods.py` 会检查：

- 当前 upstream 仍存在 `main/boards/waveshare/esp32-s3-touch-lcd-3.5/`。
- board 配置仍启用 `CONFIG_USE_WECHAT_MESSAGE_STYLE=y`。
- board 确实实例化 `StellarDisplay`。
- STELLAR 源文件都已复制。
- STELLAR 自定义 UI 没有重新加入 `lv_obj_set_style_text_font(...)` 原始字体绑定。
- 中文首页关键字仍存在。

如果 upstream 结构变化，脚本主动失败，不会默默产出半套补丁固件。
