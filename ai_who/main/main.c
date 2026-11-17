#include "lvgl_port.h"
#include "lvgl.h"
#include "esp_log.h"
#include "bsp/display.h"

static void _app_button_cb(lv_event_t *e)
{
    lv_disp_rotation_t rotation = lvgl_disp_get_rotaion();
    rotation++;
    if (rotation > LV_DISPLAY_ROTATION_270) {
        rotation = LV_DISPLAY_ROTATION_0;
    }
    lvgl_disp_set_rotaion(rotation);

    // 根据旋转方向调整 ST7789 的 gap
    bsp_lcd_handles_t display_handle = bsp_display_get_handle();
    if (rotation == LV_DISPLAY_ROTATION_0 || rotation == LV_DISPLAY_ROTATION_180) {
        // 横屏：X 偏移 20，Y 无偏移
        esp_lcd_panel_set_gap(display_handle.panel, 20, 0);
    } else {
        // 竖屏：X 无偏移，Y 可能需要 20 像素偏移（根据屏幕实际黑边调整）
        esp_lcd_panel_set_gap(display_handle.panel, 0, 20);
    }
}

void app_main(void)
{
    // 1. 初始化 LVGL（内部会调用你的 LCD 和 Touch BSP）
    lvgl_disp_init();
    esp_log_level_set("spi-master", ESP_LOG_WARN);

    // 2. 获取当前屏幕并加锁
    lv_obj_t *screen = lv_screen_active();
    lvgl_port_lock(0);
    lv_obj_clean(screen);   /* 清屏 */

    // 3. 创建文字 Label
    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_recolor(label, true);
    lv_obj_set_width(label, 280);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(label, "#ff002f " LV_SYMBOL_BATTERY_FULL " Hello world Espressif and LVGL " LV_SYMBOL_WARNING "\n # For:\nsimplier initialization\n"
                             "use BSP " LV_SYMBOL_GPS);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, -30);

    // 4. 创建按钮 Button
    lv_obj_t *btn = lv_button_create(screen);
    label = lv_label_create(btn);
    lv_label_set_text_static(label, "Rotate screen");
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -30);

    // 添加按键点击事件回调
    lv_obj_add_event_cb(btn, _app_button_cb, LV_EVENT_CLICKED, NULL);

    // 5. 解锁
    lvgl_port_unlock();
}