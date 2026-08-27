#pragma once

#include "display/lcd_display.h"

class StellarDisplay : public SpiLcdDisplay {
public:
    StellarDisplay(esp_lcd_panel_io_handle_t panel_io,
                   esp_lcd_panel_handle_t panel,
                   int width,
                   int height,
                   int offset_x,
                   int offset_y,
                   bool mirror_x,
                   bool mirror_y,
                   bool swap_xy)
        : SpiLcdDisplay(panel_io, panel, width, height, offset_x, offset_y,
                        mirror_x, mirror_y, swap_xy) {}

    void SetupUI() override;
    void SetChatMessage(const char* role, const char* content) override;
    void ClearChatMessages() override;
    void UpdateStatusBar(bool update_all = false) override;

private:
    lv_obj_t* home_layer_ = nullptr;
    lv_obj_t* time_label_ = nullptr;
    lv_obj_t* date_label_ = nullptr;
    lv_obj_t* weather_label_ = nullptr;
    lv_obj_t* ai_state_label_ = nullptr;
    lv_obj_t* network_value_label_ = nullptr;
    lv_obj_t* battery_value_label_ = nullptr;
    lv_obj_t* reminder_value_label_ = nullptr;
    lv_obj_t* avatar_image_ = nullptr;

    int cached_battery_level_ = -1;
    bool cached_charging_ = false;
    unsigned home_update_count_ = 0;

    void BuildHomeUI();
    void ShowHome();
    void HideHome();
    void UpdateHomeInfo(bool force_battery = false);

    static void TalkEventCallback(lv_event_t* event);
};
