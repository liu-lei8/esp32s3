#include "lvgl_port.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include <stdio.h>
#include <string.h>

#include "music_app.h"
#include "gui_guider.h"  // GUI Guider 2.0.1 生成的头文件
#include "wavplay.h"     // 包含 WAV 解析和底层接口
#include "my_es8311.h"   // ES8311 驱动
#include "bsp/xl9555.h"
#include "spi_sd.h"
#include "myi2s.h"

#define TAG "music_player"


// 界面句柄 
gg_ui_t guider_ui;

static song_t *_song = NULL; // 当前歌曲权柄指针

// 播放控制相关
static bool _is_playing = false;    // 一首歌是否播放结束的标志
static bool stop = false;           // 一首歌暂停的标志
static _wavctrl wavctrl; // WAV 解析信息
static FIL _audio_file;   // FatFs 文件句柄
static TaskHandle_t _music_task_handle = NULL;
static SemaphoreHandle_t _pb_sem = NULL;  // 用于定时器更新时间的信号量
static esp_timer_handle_t periodic_timer;
static volatile int32_t _pending_volume = 50; // 暂存软件音量，范围 0~100

extern esp_codec_dev_handle_t my_codec_dev;

extern SemaphoreHandle_t i2c_bus_mutex;

LV_FONT_DECLARE(font_chinese_14);

// 定时器中断回调
static void play_timer_callback(void *arg)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    SemaphoreHandle_t sem = (SemaphoreHandle_t)arg;
    if (sem != NULL) {
        xSemaphoreGiveFromISR(sem, &xHigherPriorityTaskWoken);
    }
}

static void tmr_init()
{
    _pb_sem = xSemaphoreCreateBinary();
    const esp_timer_create_args_t periodic_timer_args = {
        .callback = &play_timer_callback,
        .name = "play_timer",
        .arg = _pb_sem,
    };
    ESP_ERROR_CHECK(esp_timer_create(&periodic_timer_args, &periodic_timer));
}

#define tmr_start() ESP_ERROR_CHECK(esp_timer_start_periodic(periodic_timer, 1000000))
#define tmr_stop() ESP_ERROR_CHECK(esp_timer_stop(periodic_timer))

// 消息框函数 (保留)
static void _auto_close_msgbox(lv_timer_t *tmr)
{
    lv_obj_t *msgbox = (lv_obj_t *)lv_timer_get_user_data(tmr);
    lv_msgbox_close(msgbox);
    lv_timer_delete(tmr);
}
static void show_msgbox(const char *msg)
{
    lv_obj_t *msgbox = lv_msgbox_create(guider_ui.screen.screen);
    lv_msgbox_add_text(msgbox, msg);
    lv_timer_create((lv_timer_cb_t)_auto_close_msgbox, 1000, msgbox);
}

// 专辑图片动画 (因你的新UI有 music_image_1，这里根据需求可做调整)
static lv_anim_t _album_img_anim;
// 1. 修改动画执行回调
static void anim_scale_cb(void *var, int32_t v)
{
    lv_obj_t *album_img = (lv_obj_t *)var;
    // 使用 LVGL 9 的图片缩放 API
    lv_image_set_scale(album_img, v);
}

static void album_img_init()
{
    lv_anim_init(&_album_img_anim);
    lv_anim_set_var(&_album_img_anim, guider_ui.screen.music_image_1);
    lv_anim_set_exec_cb(&_album_img_anim, (lv_anim_exec_xcb_t)anim_scale_cb);
    
    // 假设你原来的图是 85x85，你要缩小到 75x75。
    // 比例计算：(75 / 85) * 256 ≈ 225。LVGL 的缩放比例基数中，256 代表 100%（原始大小）
    // 动画从 256 (100%) 缩减到 225 (约88%)
    lv_anim_set_values(&_album_img_anim, 256, 225); 
    
    lv_anim_set_duration(&_album_img_anim, 999);
    lv_anim_set_path_cb(&_album_img_anim, lv_anim_path_ease_in_out);
    lv_anim_set_repeat_count(&_album_img_anim, 1);
    
    // 保持原有的样式设置不变
    lv_obj_set_style_radius(guider_ui.screen.music_image_1, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_clip_corner(guider_ui.screen.music_image_1, true, 0);
    lv_obj_set_style_border_width(guider_ui.screen.music_image_1, 2, 0);
    lv_obj_set_style_border_color(guider_ui.screen.music_image_1, lv_color_hex(0x222222), 0);
}

// 播放任务 (处理底层音频数据发送)
static void music_play_task(void *pvParameters)
{
    uint32_t bytes_written = 0;
    static uint8_t tx_buf[WAV_TX_BUFSIZE];

    if (my_codec_dev == NULL) {
        _music_task_handle = NULL;
        vTaskDelete(NULL);
        return;
    }
    
    // 此时传入的 wavctrl.bps 是 24，esp_codec_dev 内部会自动配置 I2S
    if (xSemaphoreTake(i2c_bus_mutex, portMAX_DELAY) == pdTRUE) {
        es8311_update_fs(wavctrl.samplerate, wavctrl.bps);
        xSemaphoreGive(i2c_bus_mutex);
    }

    f_lseek(&_audio_file, wavctrl.datastart); // 跳过文件头

    while (_is_playing) {
        if (f_read(&_audio_file, tx_buf, WAV_TX_BUFSIZE, (UINT *)&bytes_written) == FR_OK) {
            if (bytes_written > 0) {
                
                // === 软件音量处理 ===
                float vol_scale = _pending_volume / 100.0f;
                if (_pending_volume < 100) {
                    if (wavctrl.bps == 24) {
                        // 24-bit 软件音量：针对 3 字节进行乘法
                        int sample_count = bytes_written / 3;
                        for (int i = 0; i < sample_count; i++) {
                            // 将 3 个字节拼成一个 32 位有符号数
                            int32_t sample = (tx_buf[i*3]) | (tx_buf[i*3+1] << 8) | (tx_buf[i*3+2] << 16);
                            if (sample & 0x00800000) sample |= 0xFF000000; // 符号位扩展
                            
                            sample = (int32_t)(sample * vol_scale); // 乘音量
                            
                            // 放回 3 个字节
                            tx_buf[i*3]   = sample & 0xFF;
                            tx_buf[i*3+1] = (sample >> 8) & 0xFF;
                            tx_buf[i*3+2] = (sample >> 16) & 0xFF;
                        }
                    } else if (wavctrl.bps == 16) {
                        // 16-bit 软件音量
                        int16_t *pcm_data = (int16_t *)tx_buf;
                        int sample_count = bytes_written / 2;
                        for (int i = 0; i < sample_count; i++) {
                            pcm_data[i] = (int16_t)(pcm_data[i] * vol_scale);
                        }
                    }
                }
                // ==========================

                // 直接发送原始长度，esp_codec_dev 会自动识别 24-bit
                esp_codec_dev_write(my_codec_dev, tx_buf, bytes_written);
            } else {
                break;
            }
        } else {
            break;
        }
        /* 暂停状态进入死循环 */
        while (_song->is_playing == false && _is_playing == true) {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
        vTaskDelay(pdMS_TO_TICKS(2)); 
    }

    _is_playing = false;
    f_close(&_audio_file);
    _music_task_handle = NULL;
    vTaskDelete(NULL);
}

// 播放/暂停控制
static void play_start(bool new_song)
{

    // 如果音频设备没初始化成功，直接提示并退出
    if (my_codec_dev == NULL) {
        show_msgbox("Codec Init Failed");
        return;
    }

    // 更新UI按钮图标
    lv_label_set_text(guider_ui.screen.button_str_button_str_label, LV_SYMBOL_PAUSE);
    _is_playing = true;
    _song->is_playing = true;
    stop = false;
    tmr_start();

    if (new_song) {
        // 解析新歌曲头
        if (_song->src_path) {
            // 确保 wavctrl 清零
            memset(&wavctrl, 0, sizeof(_wavctrl)); 
            uint8_t res = wav_decode_init((uint8_t *)_song->src_path, &wavctrl);
            if (res == 0 && wavctrl.samplerate > 0) {
                _song->total = wavctrl.totsec;
                _song->current = 0;
                f_open(&_audio_file, _song->src_path, FA_READ);
                
                // 创建播放任务
                if (_music_task_handle == NULL) {
                    xTaskCreatePinnedToCore(music_play_task, "music_play_task", 10240, NULL, 5, &_music_task_handle, 0);
                }
            } else {
                show_msgbox("WAV decode failed");
            }
        }
    } else {
        /* 一首歌播放完毕后，点击播放按钮重新开始播放 */
        if (_music_task_handle == NULL) {
            f_open(&_audio_file, _song->src_path, FA_READ);
            xTaskCreatePinnedToCore(music_play_task, "music_play_task", 10240, NULL, 5, &_music_task_handle, 0);
        }
    }
}

static void play_stop(bool clear)
{
    /* 这里必须用stop标志而不能使用_song->is_playing作为标志，因为切换歌的时候下一首它一定为假*/
    if (stop != true)
    {
        lv_label_set_text(guider_ui.screen.button_str_button_str_label, LV_SYMBOL_PLAY);
        _song->is_playing = false;
        stop = true;
        tmr_stop();
    }
    
    if (clear) {
        // 停止并重新开始
        _song->current = 0;
        if (_music_task_handle != NULL) {   // 切换上一首或下一首通知播放任务退出
            _is_playing = false; // 通知任务退出
            while (_music_task_handle != NULL) vTaskDelay(10);
        }
    }
}

// 上一首 / 下一首
static void prev_event_handler(lv_event_t *e)
{
    if (_song && _song->prev) {
        _song = _song->prev;
        play_stop(true); // 清理当前
        music_player_update_info(_song);
        play_start(true);
    } else {
        show_msgbox("not find prev file");
    }
}

static void next_event_handler(lv_event_t *e)
{
    if (_song && _song->next) {
        _song = _song->next;
        play_stop(true);
        music_player_update_info(_song);
        play_start(true);
    } else {
        show_msgbox("not find next file");
    }
}

// 播放/暂停按键
static void play_pause_event_handler(lv_event_t *e)
{
    if (_song == NULL) {
        show_msgbox("No song loaded");
        return;
    }

    if (!_song->is_playing) {
        play_start(false);
    } else {
        play_stop(false);
    }
}

// 音量滑块
static void volume_event_handler(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t volume = lv_slider_get_value(slider);
    
    if (volume == 0)
        lv_label_set_text(guider_ui.screen.music_volume, LV_SYMBOL_MUTE);
    else if (volume < 66)
        lv_label_set_text(guider_ui.screen.music_volume, LV_SYMBOL_VOLUME_MID);
    else
        lv_label_set_text(guider_ui.screen.music_volume, LV_SYMBOL_VOLUME_MAX);
    
    // 不直接写硬件，只记录
    _pending_volume = volume;
}

// 更新进度与时间
static void play_pb_update()
{
    if (_song == NULL || _song->total == 0) return;
    
    // 这里利用已经读取的字节数来计算真实进度
    if (_song->is_playing) {
        long long fpos = f_tell(&_audio_file) - wavctrl.datastart;
        _song->current = (fpos * wavctrl.totsec) / wavctrl.datasize;
    }
    
    uint8_t percent = (_song->current * 100) / _song->total;
    lv_bar_set_value(guider_ui.screen.progress_bar_bar_1, percent, LV_ANIM_ON);
    
    char time_str[20];
    uint8_t current_min = _song->current / 60;
    uint8_t current_sec = _song->current % 60;
    uint8_t total_min = _song->total / 60;
    uint8_t total_sec = _song->total % 60;
    
    snprintf(time_str, sizeof(time_str), "%02d:%02d / %02d:%02d", 
             current_min, current_sec, total_min, total_sec);
    lv_label_set_text(guider_ui.screen.progress_bar_label_time, time_str);
    
    lv_anim_start(&_album_img_anim);
}

// 绑定事件
static void event_bind()
{
    lv_obj_add_event_cb(guider_ui.screen.music_slider_1, volume_event_handler, LV_EVENT_VALUE_CHANGED, NULL);       /* 音量滑轨 */
    lv_obj_add_event_cb(guider_ui.screen.button_button_str, play_pause_event_handler, LV_EVENT_CLICKED, NULL);              /* 开始或暂停播放 */
    lv_obj_add_event_cb(guider_ui.screen.button_button_prev, prev_event_handler, LV_EVENT_CLICKED, NULL);               /* 上一首 */
    lv_obj_add_event_cb(guider_ui.screen.button_button_next, next_event_handler, LV_EVENT_CLICKED, NULL);               /* 下一首 */
}

void music_player_init(void)
{

    // 1. 初始化界面 (调用你生成的 setup_screen)
    setup_screen(&guider_ui);
    lv_screen_load(guider_ui.screen.screen);
    
    // 2. 绑定事件
    event_bind();
    
    // 3. 初始化定时器
    tmr_init();
    
    // 4. 初始化动画
    album_img_init();

    // 5. 获取歌曲列表
    _song = song_list_first();

    // 6. 更新音乐信息
    music_player_update_info(_song);
}

void music_player_update_info(song_t *song)
{
    if (song == NULL) return;
    _song = song;
    
    // === 设置歌名 ===
    if (song->song) {
        lv_label_set_text(guider_ui.screen.music_label_song, song->song);
        lv_obj_set_style_text_font(guider_ui.screen.music_label_song, &font_chinese_14, 0);
    } else {
        lv_label_set_text(guider_ui.screen.music_label_song, "Unknown");
    }
    
    // === 设置歌手 ===
    if (song->artist) {
        lv_label_set_text(guider_ui.screen.music_label_artist, song->artist);
        lv_obj_set_style_text_font(guider_ui.screen.music_label_artist, &font_chinese_14, 0);
    } else {
        lv_label_set_text(guider_ui.screen.music_label_artist, "Unknown");
    }
    
    // 设置专辑图
    if (song->album_img) 
        lv_image_set_src(guider_ui.screen.music_image_1, song->album_img);
    else 
        lv_image_set_src(guider_ui.screen.music_image_1, &default_85x85_RGB565A8);
    
    play_pb_update();
}

void music_player_task(void *arg)
{
    play_start(true);
    while (1) {
        if (xSemaphoreTake(_pb_sem, 0) == pdTRUE) {
            if (_song != NULL && _song->is_playing && _is_playing) {
                if (_song->total > 0) {
                    // ====== 关键修改：加锁保护 LVGL 对象 ======
                    lvgl_port_lock(0);
                    play_pb_update();
                    lvgl_port_unlock();
                    // ===========================================
                }
            }
        }
        vTaskDelay(20);
    }
}

void lvgl_music_app(void)
{
    esp_err_t ret = ESP_FAIL;

    //创建互斥锁
    i2c_bus_mutex = xSemaphoreCreateMutex();

    // 1. 初始化屏幕
    lvgl_disp_init();
    // 2. 挂载SD卡
    // spi2_init();     // 初始化屏幕已经对SPI2初始化了
    sd_spi_mount_init();
    // 3. I2S初始化
    myi2s_init();
    // 4. 开启音频功放使能 (PA_EN)
    if (xSemaphoreTake(i2c_bus_mutex, portMAX_DELAY) == pdTRUE) {
        xl9555_pin_write_bsp(SPK_EN_IO, 1);
        vTaskDelay(pdMS_TO_TICKS(1000)); // 给 ES8311 和功放 1000ms 的启动稳定时间
        // 编码器初始化
        ret = es8311_init();
        xSemaphoreGive(i2c_bus_mutex);
    }
    if (ret != ESP_OK) {
        ESP_LOGE("MAIN", "ES8311 init failed! Error: %d", ret);
    }

    if (xSemaphoreTake(i2c_bus_mutex, portMAX_DELAY) == pdTRUE) {
        esp_codec_dev_set_out_vol(my_codec_dev, 100); // 设置默认音量 100%,之后改用软件调节
        xSemaphoreGive(i2c_bus_mutex);
    }

    // 5. 音乐播放器应用,创建页面
    lvgl_port_lock(0);
    music_player_init();
    lvgl_port_unlock();

    // 启动触摸读取任务
    xTaskCreatePinnedToCore(touch_read_task, "touch_read", 3072, NULL, 2, NULL, 1);

    // 6. 开启音乐播放器任务
    xTaskCreatePinnedToCore(music_player_task, "music_player", 2048, NULL, 5, NULL, 0);
}