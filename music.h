#ifndef MUSIC_H
#define MUSIC_H

#define MUSIC_WAV    "/tmp/tetris_music.wav"
#define SFX_ROTATE   "/tmp/tetris_rotate.wav"
#define SFX_LAND     "/tmp/tetris_land.wav"
#define SFX_CLEAR    "/tmp/tetris_clear.wav"
#define SFX_GAMEOVER "/tmp/tetris_gameover.wav"

void init_sounds();
void play_sound(const char *path);
void start_music();
void stop_music();
void set_music_speed(int gravity_timer);

#endif
