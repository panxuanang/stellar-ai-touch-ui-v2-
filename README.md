# 星语伴侣 / STELLAR AI — Touch UI V2

目标开发板：**Waveshare ESP32-S3-Touch-LCD-3.5（不是 3.5B）**  
逻辑显示：**480×320 横屏**  
基础源码：`78/xiaozhi-esp32` 当前主线  
构建方式：GitHub Actions，生成可直接烧录的 `merged-binary.bin`

## 这一版为什么是 V2

Touch UI V1 已经成功通过 GitHub Actions 编译，但实机在连上网络后出现反复重启。

检查 V1 与当前 xiaozhi 显示/资源代码后，发现一个与“联网/资源加载后才出问题”高度吻合的风险：V1 自定义 Label 把当时主题中的 `lv_font_t*` 原始指针固定进了自己的样式；xiaozhi 的 assets 应用流程会替换主题字体，并在重新绑定主题后释放旧字体 owner。原生 `LcdDisplay::SetTheme()` 只负责重新绑定它认识的原生控件，并不知道 V1 新建的自定义 Label，因此 V1 的自定义控件可能继续引用已经失效的旧字体。

V2 已经从结构上去掉这个风险：**所有 STELLAR 中文 Label 都不再设置自己的 text_font，而是继承 active screen 的字体。** 当 xiaozhi 更换运行时字体时，首页会跟随屏幕字体一起更新。

同时 V2 取消了在 LVGL 临界区里做额外电量 I2C 查询的做法，并把首页电量刷新降到低频。

> 这两个修改都是针对稳定性的代码修正。没有串口崩溃日志时，不能把 V1 的根因 100% 定死；如果 V2 仍重启，请保留串口日志，我们会按实际 panic/backtrace 定位，而不是继续猜。

## V2 UI

V2 不再沿用 V1 的通用“手机仪表盘”外观，而是直接参考你已经实机使用过的 `panxuanang/xingyu-rlcd` 星语伴侣 RLCD 设计：

- 左上：今天 / 日期 / 时间 / 天气
- 左下：AI 助手 / 当前状态 / 对话入口
- 中间：动漫人物
- 右上：星语伴侣 / STELLAR AI
- 右中：网络 / 电量 / 设备状态
- 右下：今日提醒
- 点击人物或 AI 卡片：进入 AI 对话
- 对话页：继续使用 xiaozhi 原生 WeChat 风格可滚动聊天页

预览：`preview/Touch_UI_V2_480x320.png`

天气和今日提醒在 V2 仍是诚实占位数据，不伪造实时内容。先解决稳定性和首页/聊天体验，再在 V3 接真实数据。

## GitHub 仓库应该长这样

```text
.github/
  workflows/
    build-stellar-v2.yml
overlay/
  main/display/stellar/
    stellar_display.h
    stellar_display.cc
    stellar_avatar.h
    stellar_avatar.c
scripts/
  apply_mods.py
  prepare_secret_config.py
preview/
docs/
CHANGELOG.md
README.md
VERSION
build-stellar-v2.yml_COPY_THIS_TO_.github_workflows.txt
```

## 从 V1 仓库升级到 V2

推荐最简单的方法：把 V2 ZIP 解压后，将里面所有文件上传覆盖到你现在的 GitHub 仓库。

因为 `.github` 在 Windows/浏览器里可能被当成隐藏目录，所以额外提供了：

`build-stellar-v2.yml_COPY_THIS_TO_.github_workflows.txt`

如果 `.github` 传不上去，在 GitHub 网页：

1. `Add file` → `Create new file`
2. 文件名输入 `.github/workflows/build-stellar-v2.yml`
3. 打开上述 COPY 文件，把内容全部复制进去
4. `Commit changes`

建议之后把旧的 `.github/workflows/build-stellar-v1.yml` 删除，避免 Actions 左侧同时出现 V1/V2 搞混。

## 在线编译

进入 GitHub：

`Actions` → `Build STELLAR AI Touch UI V2` → `Run workflow`

`upstream_ref` 第一轮保持 `main`。

编译成功后下载 Artifact：

`STELLAR_AI_Touch_UI_V2_<运行编号>`

里面会有：

```text
merged-binary.bin
STELLAR_AI_Touch_UI_V2_merged-binary.bin
SHA256SUMS.txt
BUILD_INFO.txt
```

两个 BIN 内容相同。烧录 `merged-binary.bin` 即可。

`BUILD_INFO.txt` 从 V2 开始会记录实际 upstream Git commit，后续出现问题可以精确追踪。

## V2 不修改哪些东西

- LCD 初始化
- ST7796 初始化表
- SPI 引脚/频率
- Touch 初始化
- FT6336/FT5x06-compatible 驱动
- I2C 引脚
- AXP2101
- 音频硬件

UI 只通过 `StellarDisplay` 接入现有 `SpiLcdDisplay`，符合“UI 与硬件底层分开”的维护原则。

## 如果 V2 仍然重启

请不要连续试随机版本。获取串口最后一次重启前后的日志，重点保留：

- `Guru Meditation Error`
- `LoadProhibited` / `StoreProhibited`
- `assert failed`
- `abort()`
- `Backtrace:`
- `rst:` / reset reason

然后按 **Touch UI V2** 继续修。详见 `docs/REBOOT_DIAGNOSIS.md`。
