# STELLAR AI Touch UI 版本记录

## Touch UI V2

相对 Touch UI V1 的正式修改：

1. **修复联网后反复重启的高风险点**：V1 为自定义 Label 保存了 `current_theme_` 的原始 `lv_font_t*`。xiaozhi 在 assets 加载后会替换运行时字体，旧字体对象随后可释放；V2 不再给自定义中文 Label 固定原始字体指针，全部继承屏幕当前字体。
2. **UI 全面中文化**：星语伴侣、AI 助手、设备状态、今日提醒、网络、电量、状态等均使用中文。
3. **首页重新按原 RLCD 星语伴侣布局设计**：左上时间/天气、左下 AI 对话入口、中央动漫人物、右上品牌、右中状态、右下今日提醒。
4. **保留基础触摸入口**：点击 AI 卡片、人物、人物下方入口均可进入 AI 对话；不加入滑动/复杂手势。
5. **继续使用 xiaozhi 原生 WeChat 风格聊天页**：AI 字幕不做假流式、不做本地切句。
6. **降低额外硬件访问**：自定义首页电量只低频刷新，并且 I2C 查询不再放在 LVGL 锁内部。
7. **不修改 LCD/Touch 底层**：ST7796/FT6336-compatible/SPI/I2C/AXP2101 初始化保持 upstream 原样。
8. **构建信息增加 upstream commit SHA**，方便以后定位到底编译的是哪一版源码。

## Touch UI V1

- 第一版 480x320 彩色首页。
- 点击人物进入 AI。
- GitHub Actions + overlay + apply_mods 在线编译链路已实测成功，可生成 merged-binary.bin。
- 实机发现联网后反复重启，因此不再作为推荐烧录版本。
