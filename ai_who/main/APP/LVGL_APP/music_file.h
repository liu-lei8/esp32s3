#ifndef _MUSIC_FILE_H_
#define _MUSIC_FILE_H_

#include "esp_vfs_fat.h"
#include "ff.h"
#include <stdbool.h>

/**
 * @brief 歌曲信息
 */
struct SONG_T
{
    struct
    {                     // 歌曲信息 开始
        char *album_img;  // 图片路径
        char *song;       // 歌曲名
        char *artist;     // 演唱者
        char *src_path;   // 歌曲路径
        FILE *fd;         // 文件权柄 (在WAV中我们直接用FatFs的FIL句柄)
        uint32_t total;   // 总时长 (秒钟)
        uint32_t current; // 播放时长 (秒钟)
        bool is_playing;  // 播放中标识
    }; 
    struct SONG_T *prev; // 上一首
    struct SONG_T *next; // 下一首
};

typedef struct SONG_T song_t;

#define SONG_CONFIG_DEFAULE() \
    {                         \
        .album_img = NULL,    \
        .fd = NULL,           \
        .prev = NULL,         \
        .next = NULL,         \
        .src_path = NULL,     \
        .song = NULL,         \
        .artist = NULL,       \
        .total = 0,           \
        .current = 0,         \
        .is_playing = false}

/**
 * @brief 获取当前的歌曲列表（根据WAV文件构建双向链表）
 * 
 * @param music_dir 音频文件夹路径，例如 "0:/MUSIC"
 * @return song_t* 链表头指针
 */
song_t *song_list_build(const char *music_dir);

/**
 * @brief 获取第一首歌
 */
song_t *song_list_first();

#endif