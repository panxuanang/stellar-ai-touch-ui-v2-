# Touch UI V1 联网后反复重启：代码检查记录

## 已发现的高风险点

V1 在 `BuildHomeUI()` 中取得：

```cpp
auto* lvgl_theme = static_cast<LvglTheme*>(current_theme_);
const lv_font_t* font = lvgl_theme->text_font()->font();
```

之后把这个 raw pointer 设置到每个自定义 Label：

```cpp
lv_obj_set_style_text_font(label, font, 0);
```

当前 xiaozhi 的 `LvglDisplay::SetTextFont()` 会替换 light/dark theme 的字体 owner，调用 `SetTheme(current_theme_)` 重新绑定原生样式，然后释放 previous font owner。

STELLAR V1 新增的 Label 不是原生 `LcdDisplay::SetTheme()` 已知控件，因此存在继续持有旧 `lv_font_t*` 的风险。下次 LVGL 重绘该 Label 时可能访问失效字体内存。

## V2 修正

V2 的 `MakeLabel()` 不设置 `text_font`：

```cpp
lv_obj_t* label = lv_label_create(parent);
lv_label_set_text(label, text);
lv_obj_set_style_text_color(label, ...);
```

Label 从 active screen 继承当前字体。xiaozhi 换字体时只要更新 screen font，STELLAR 控件即可跟随，不持有旧字体对象的 raw pointer。

`apply_mods.py` 还会在 GitHub Actions 中检查 STELLAR 源码，若再次出现真正的 `lv_obj_set_style_text_font(...)` 调用则直接停止构建。

## 第二项稳定性调整

V1 首页信息更新在 LVGL lock 内执行 `Board::GetBatteryLevel()`。V2 改为：

1. 在锁内只检查首页是否可见；
2. 释放 LVGL lock；
3. 低频读取电量；
4. 再加锁只更新 Label。

这样避免 I2C/PMIC 访问占用 LVGL 临界区。

## 仍需要实机验证

没有 V1 的串口 panic/backtrace，所以上述是“从代码找到的高概率故障点”，不是凭日志证实的唯一根因。

如果 V2 仍然复位，需要串口日志来判断是字体访问、看门狗、供电、电源管理、堆内存还是其它原因。
