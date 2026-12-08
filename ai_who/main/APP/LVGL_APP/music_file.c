#include "music_file.h"
#include <string.h>
#include <stdlib.h>

static song_t *_song_list = NULL;

song_t *song_list_build(const char *music_dir)
{
    FF_DIR dir;
    FILINFO *fno;
    song_t *head = NULL;
    song_t *tail = NULL;
    song_t *new_song = NULL;

    if (_song_list != NULL) {
        // 实际工程中应遍历释放节点内存
        _song_list = NULL;
    }

    fno = (FILINFO *)malloc(sizeof(FILINFO));
    if (!fno) return NULL;

    FRESULT res = f_opendir(&dir, music_dir);
    if (res != FR_OK) {
        ESP_LOGE("MUSIC", "f_opendir failed! res = %d, path = %s", res, music_dir);
        free(fno);
        return NULL;
    }
    ESP_LOGI("MUSIC", "opendir success! path = %s", music_dir);

    while (1) {
        res = f_readdir(&dir, fno);
        if (res != FR_OK || fno->fname[0] == 0) break;

        ESP_LOGI("MUSIC", "found file: %s", fno->fname);

        // 过滤掉目录，只处理 .wav 文件 (你可以根据实际后缀调整)
        if (!(fno->fattrib & AM_DIR) && strstr(fno->fname, ".wav") != NULL) {
            new_song = (song_t *)heap_caps_malloc(sizeof(song_t), MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
            if (!new_song) continue;

            memset(new_song, 0, sizeof(song_t));
            
            // 构建路径
            int path_len = strlen(music_dir) + strlen(fno->fname) + 2;
            new_song->src_path = (char *)malloc(path_len);
            snprintf(new_song->src_path, path_len, "%s/%s", music_dir, fno->fname);
            
            // 截取歌名（ "歌手-歌名.wav"）
            char *ext = strstr(fno->fname, ".wav");
            if (ext) {
                int name_len = ext - fno->fname;
                new_song->artist = (char *)malloc(name_len + 1);
                strncpy(new_song->artist, fno->fname, name_len);
                new_song->artist[name_len] = '\0';
                
                // 简易解析歌名（文件名有 '-'）
                char *dash = strchr(new_song->artist, '-');
                if (dash) {
                    *dash = '\0';
                    new_song->song = strdup(dash + 1);
                } else {
                    new_song->song = strdup("Unknown");
                }
            }
            
            // 其他字段
            new_song->album_img = NULL;
            new_song->fd = NULL;
            new_song->total = 0; // 初始化，在播放时解析实际时长
            new_song->current = 0;
            new_song->is_playing = false;
            new_song->next = NULL;
            new_song->prev = NULL;

            // 连入双向链表
            if (!head) {
                head = new_song;
                tail = new_song;
            } else {
                tail->next = new_song;
                new_song->prev = tail;
                tail = new_song;
            }
        }
    }

    f_closedir(&dir);
    free(fno);

    _song_list = head;
    return _song_list;
}

song_t *song_list_first()
{
    _song_list = song_list_build("0:/MUSIC");
    return _song_list;
}