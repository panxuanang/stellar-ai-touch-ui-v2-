#include "stellar_display.h"

#include "stellar_avatar.h"
#include "application.h"
#include "board.h"
#include "device_state.h"

#include <cstdio>
#include <cstring>
#include <ctime>

namespace {
// Touch UI V2: color interpretation of the user's Xingyu RLCD dashboard.
// IMPORTANT: no custom label stores a raw pointer to the current theme font.
// All Chinese labels inherit the active screen font so xiaozhi can safely
// replace the runtime font after assets are loaded.
constexpr uint32_t kBg = 0x071020;
constexpr uint32_t kPaper = 0xF5F0E8;
constexpr uint32_t kPaperAlt = 0xE9EEF7;
constexpr uint32_t kInk = 0x111827;
constexpr uint32_t kMutedInk = 0x536176;
constexpr uint32_t kLine = 0x7184A6;
constexpr uint32_t kCyan = 0x43D8FF;
constexpr uint32_t kPurple = 0x9B7BFF;
constexpr uint32_t kGreen = 0x23C483;
constexpr uint32_t kAmber = 0xE3A524;
constexpr uint32_t kRed = 0xE35A67;
constexpr uint32_t kDarkPanel = 0x101E39;
constexpr uint32_t kDarkPanel2 = 0x132747;
constexpr uint32_t kWhite = 0xF7FAFF;
constexpr uint32_t kSoft = 0xB8C7E3;

lv_obj_t* MakeCard(lv_obj_t* parent, int x, int y, int w, int h, uint32_t bg,
                   uint32_t border = kLine, int radius = 10) {
    lv_obj_t* card = lv_obj_create(parent);
    lv_obj_set_pos(card, x, y);
    lv_obj_set_size(card, w, h);
    lv_obj_set_style_radius(card, radius, 0);
    lv_obj_set_style_bg_color(card, lv_color_hex(bg), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(border), 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_set_scrollbar_mode(card, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

lv_obj_t* MakeLabel(lv_obj_t* parent, const char* text, int x, int y, uint32_t color) {
    lv_obj_t* label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    // Do NOT call lv_obj_set_style_text_font() here. xiaozhi can hot-swap
    // the screen text font after network/assets initialization. Inheriting the
    // screen font avoids stale lv_font_t pointers and also enables Chinese.
    return label;
}

void MakeDivider(lv_obj_t* parent, int x, int y, int w, uint32_t color) {
    lv_obj_t* line = lv_obj_create(parent);
    lv_obj_set_pos(line, x, y);
    lv_obj_set_size(line, w, 1);
    lv_obj_set_style_radius(line, 0, 0);
    lv_obj_set_style_bg_color(line, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_60, 0);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_set_style_pad_all(line, 0, 0);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE);
}

const char* StateText(DeviceState state) {
    switch (state) {
        case kDeviceStateStarting:
            return "启动中";
        case kDeviceStateWifiConfiguring:
            return "等待配网";
        case kDeviceStateIdle:
            return "待命中";
        case kDeviceStateConnecting:
            return "连接中";
        case kDeviceStateListening:
            return "正在聆听";
        case kDeviceStateSpeaking:
            return "正在回答";
        case kDeviceStateNotifying:
            return "消息提醒";
        case kDeviceStateUpgrading:
            return "正在升级";
        case kDeviceStateActivating:
            return "正在激活";
        case kDeviceStateAudioTesting:
            return "音频测试";
        case kDeviceStateFatalError:
            return "系统异常";
        case kDeviceStateUnknown:
        default:
            return "状态未知";
    }
}

const char* NetworkText(DeviceState state) {
    switch (state) {
        case kDeviceStateStarting:
        case kDeviceStateWifiConfiguring:
        case kDeviceStateConnecting:
            return "连接中";
        case kDeviceStateFatalError:
            return "异常";
        case kDeviceStateUnknown:
            return "未知";
        default:
            return "已连接";
    }
}
}  // namespace

void StellarDisplay::SetupUI() {
    // Keep xiaozhi's native WeChat-style conversation screen intact.
    LcdDisplay::SetupUI();

    {
        DisplayLockGuard lock(this);
        BuildHomeUI();
    }

    UpdateHomeInfo(true);
}

void StellarDisplay::BuildHomeUI() {
    lv_obj_t* screen = lv_screen_active();

    home_layer_ = lv_obj_create(screen);
    lv_obj_set_pos(home_layer_, 0, 0);
    lv_obj_set_size(home_layer_, width_, height_);
    lv_obj_set_style_radius(home_layer_, 0, 0);
    lv_obj_set_style_bg_color(home_layer_, lv_color_hex(kBg), 0);
    lv_obj_set_style_bg_opa(home_layer_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(home_layer_, 0, 0);
    lv_obj_set_style_pad_all(home_layer_, 0, 0);
    lv_obj_set_scrollbar_mode(home_layer_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(home_layer_, LV_OBJ_FLAG_SCROLLABLE);

    // Left top: date / time / weather, adapted from the RLCD V7 layout.
    lv_obj_t* clock_card = MakeCard(home_layer_, 8, 8, 150, 104, kPaper, kCyan);
    MakeLabel(clock_card, "今天", 10, 7, kMutedInk);
    date_label_ = MakeLabel(clock_card, "日期同步中", 56, 7, kInk);
    time_label_ = MakeLabel(clock_card, "--:--", 10, 35, kInk);
    lv_obj_set_style_text_letter_space(time_label_, 2, 0);
    MakeDivider(clock_card, 10, 65, 130, kLine);
    weather_label_ = MakeLabel(clock_card, "天气 --°C", 10, 73, kMutedInk);

    // Left bottom: AI panel. This entire panel is a forgiving touch target.
    lv_obj_t* ai_card = MakeCard(home_layer_, 8, 120, 150, 142, kDarkPanel2, kPurple);
    MakeLabel(ai_card, "AI 助手", 11, 8, kWhite);
    MakeDivider(ai_card, 10, 35, 130, kLine);
    ai_state_label_ = MakeLabel(ai_card, "待命中", 11, 45, kGreen);
    MakeLabel(ai_card, "我是星语，随时都在", 11, 74, kSoft);
    MakeLabel(ai_card, "点击这里或人物", 11, 101, kCyan);
    MakeLabel(ai_card, "开始 AI 对话", 11, 121, kWhite);
    lv_obj_add_flag(ai_card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ai_card, TalkEventCallback, LV_EVENT_CLICKED, this);

    // Center character: visual focus, just like the RLCD version.
    avatar_image_ = lv_image_create(home_layer_);
    lv_image_set_src(avatar_image_, &stellar_avatar);
    lv_obj_set_pos(avatar_image_, 165, 43);
    lv_obj_add_flag(avatar_image_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(avatar_image_, TalkEventCallback, LV_EVENT_CLICKED, this);

    // Center caption keeps the home screen understandable even if touch is poor.
    lv_obj_t* caption = MakeCard(home_layer_, 169, 260, 142, 51, kDarkPanel, kLine, 8);
    MakeLabel(caption, "点击人物进入 AI", 8, 6, kCyan);
    MakeLabel(caption, "也可使用 BOOT 键", 8, 28, kSoft);
    lv_obj_add_flag(caption, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(caption, TalkEventCallback, LV_EVENT_CLICKED, this);

    // Right top: product identity, matching the original Xingyu dashboard hierarchy.
    lv_obj_t* brand_card = MakeCard(home_layer_, 319, 8, 153, 58, kPaper, kPurple);
    MakeLabel(brand_card, "星语伴侣", 12, 8, kInk);
    MakeLabel(brand_card, "STELLAR AI", 12, 32, kMutedInk);

    // Right middle: compact system status.
    lv_obj_t* status_card = MakeCard(home_layer_, 319, 74, 153, 102, kDarkPanel, kCyan);
    MakeLabel(status_card, "设备状态", 11, 7, kWhite);
    MakeDivider(status_card, 10, 32, 133, kLine);
    MakeLabel(status_card, "网络", 11, 40, kSoft);
    network_value_label_ = MakeLabel(status_card, "连接中", 72, 40, kCyan);
    MakeLabel(status_card, "电量", 11, 65, kSoft);
    battery_value_label_ = MakeLabel(status_card, "--", 72, 65, kGreen);

    // Right bottom: reminder card from the RLCD design. V2 deliberately uses
    // an honest placeholder until a reminder backend is connected.
    lv_obj_t* memo_card = MakeCard(home_layer_, 319, 184, 153, 78, kPaperAlt, kAmber);
    MakeLabel(memo_card, "今日提醒", 11, 7, kInk);
    MakeDivider(memo_card, 10, 33, 133, kLine);
    reminder_value_label_ = MakeLabel(memo_card, "暂无待办", 11, 43, kMutedInk);

    // Bottom-right version marker. Keep every real revision obvious on-device.
    lv_obj_t* version = MakeCard(home_layer_, 319, 270, 153, 41, kDarkPanel, kLine, 8);
    MakeLabel(version, "Touch UI V2", 11, 8, kPurple);

    // Decorative slim divider around the character, manga-panel inspired.
    lv_obj_t* accent_left = lv_obj_create(home_layer_);
    lv_obj_set_pos(accent_left, 160, 18);
    lv_obj_set_size(accent_left, 2, 229);
    lv_obj_set_style_radius(accent_left, 1, 0);
    lv_obj_set_style_bg_color(accent_left, lv_color_hex(kCyan), 0);
    lv_obj_set_style_bg_opa(accent_left, LV_OPA_50, 0);
    lv_obj_set_style_border_width(accent_left, 0, 0);
    lv_obj_set_style_pad_all(accent_left, 0, 0);
    lv_obj_remove_flag(accent_left, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* accent_right = lv_obj_create(home_layer_);
    lv_obj_set_pos(accent_right, 313, 18);
    lv_obj_set_size(accent_right, 2, 229);
    lv_obj_set_style_radius(accent_right, 1, 0);
    lv_obj_set_style_bg_color(accent_right, lv_color_hex(kPurple), 0);
    lv_obj_set_style_bg_opa(accent_right, LV_OPA_50, 0);
    lv_obj_set_style_border_width(accent_right, 0, 0);
    lv_obj_set_style_pad_all(accent_right, 0, 0);
    lv_obj_remove_flag(accent_right, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_move_foreground(home_layer_);
}

void StellarDisplay::TalkEventCallback(lv_event_t* event) {
    if (lv_event_get_code(event) != LV_EVENT_CLICKED) {
        return;
    }

    auto* self = static_cast<StellarDisplay*>(lv_event_get_user_data(event));
    if (self == nullptr) {
        return;
    }

    auto& app = Application::GetInstance();
    DeviceState state = app.GetDeviceState();

    // Do not start a chat while firmware/network activation is incomplete.
    if (state == kDeviceStateStarting || state == kDeviceStateWifiConfiguring ||
        state == kDeviceStateActivating || state == kDeviceStateUpgrading ||
        state == kDeviceStateFatalError) {
        return;
    }

    // LVGL event callbacks already run in LVGL context.
    if (self->home_layer_ != nullptr) {
        lv_obj_add_flag(self->home_layer_, LV_OBJ_FLAG_HIDDEN);
    }

    app.ToggleChatState();
}

void StellarDisplay::ShowHome() {
    DisplayLockGuard lock(this);
    if (home_layer_ == nullptr) {
        return;
    }
    lv_obj_remove_flag(home_layer_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(home_layer_);
}

void StellarDisplay::HideHome() {
    DisplayLockGuard lock(this);
    if (home_layer_ != nullptr) {
        lv_obj_add_flag(home_layer_, LV_OBJ_FLAG_HIDDEN);
    }
}

void StellarDisplay::SetChatMessage(const char* role, const char* content) {
    // Only actual user/assistant content switches to the native conversation page.
    if (content != nullptr && content[0] != '\0' && role != nullptr &&
        (std::strcmp(role, "user") == 0 || std::strcmp(role, "assistant") == 0)) {
        HideHome();
    }
    LcdDisplay::SetChatMessage(role, content);
}

void StellarDisplay::ClearChatMessages() {
    LcdDisplay::ClearChatMessages();
    ShowHome();
}

void StellarDisplay::UpdateStatusBar(bool update_all) {
    // Keep all native xiaozhi status behavior on the conversation screen.
    LvglDisplay::UpdateStatusBar(update_all);
    UpdateHomeInfo(update_all);
}

void StellarDisplay::UpdateHomeInfo(bool force_battery) {
    // Check visibility under the LVGL lock, then release the lock before any
    // board/I2C query. This keeps hardware access out of the LVGL critical section.
    {
        DisplayLockGuard lock(this);
        if (home_layer_ == nullptr || lv_obj_has_flag(home_layer_, LV_OBJ_FLAG_HIDDEN)) {
            return;
        }
    }

    std::time_t now = std::time(nullptr);
    std::tm local_tm = {};
    localtime_r(&now, &local_tm);

    char time_buffer[16] = "--:--";
    char date_buffer[32] = "日期同步中";
    if (local_tm.tm_year + 1900 >= 2024) {
        std::strftime(time_buffer, sizeof(time_buffer), "%H:%M", &local_tm);
        std::snprintf(date_buffer, sizeof(date_buffer), "%04d/%02d/%02d",
                      local_tm.tm_year + 1900, local_tm.tm_mon + 1, local_tm.tm_mday);
    }

    DeviceState state = Application::GetInstance().GetDeviceState();

    // Do not duplicate xiaozhi's frequent battery polling. Only refresh our
    // dashboard cache occasionally, and only while the home layer is visible.
    if (force_battery || cached_battery_level_ < 0 || (home_update_count_++ % 30U) == 0U) {
        int level = 0;
        bool charging = false;
        bool discharging = false;
        if (Board::GetInstance().GetBatteryLevel(level, charging, discharging)) {
            cached_battery_level_ = level;
            cached_charging_ = charging;
        }
    }

    char battery_buffer[24];
    if (cached_battery_level_ >= 0) {
        std::snprintf(battery_buffer, sizeof(battery_buffer),
                      cached_charging_ ? "%d%% 充电" : "%d%%", cached_battery_level_);
    } else {
        std::snprintf(battery_buffer, sizeof(battery_buffer), "--");
    }

    DisplayLockGuard lock(this);
    if (home_layer_ == nullptr || lv_obj_has_flag(home_layer_, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }

    lv_label_set_text(time_label_, time_buffer);
    lv_label_set_text(date_label_, date_buffer);
    lv_label_set_text(ai_state_label_, StateText(state));
    lv_label_set_text(network_value_label_, NetworkText(state));
    lv_obj_set_style_text_color(
        ai_state_label_,
        lv_color_hex(state == kDeviceStateIdle ? kGreen
                     : (state == kDeviceStateFatalError ? kRed : kWhite)),
        0);
    lv_label_set_text(battery_value_label_, battery_buffer);

    // V2 keeps weather/reminder placeholders honest. Data integration comes later.
    if (weather_label_ != nullptr) {
        lv_label_set_text(weather_label_, "天气 --°C");
    }
    if (reminder_value_label_ != nullptr) {
        lv_label_set_text(reminder_value_label_, "暂无待办");
    }
}
