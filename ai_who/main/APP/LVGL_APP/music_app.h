#ifndef _MUSIC_APP_
#define _MUSIC_APP_

#include "music_file.h"

void music_player_init();
void music_player_update_info(song_t *song);
void music_player_task(void *arg);
void lvgl_music_app(void);

#endif