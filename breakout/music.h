#ifndef BREAKOUT_MUSIC_H
#define BREAKOUT_MUSIC_H

#define BREAKOUT_MUSIC_WAV "/tmp/breakout_music.wav"
#define SFX_BOUNCE         "/tmp/breakout_bounce.wav"
#define SFX_LOSE           "/tmp/breakout_lose.wav"
#define SFX_BREAK          "/tmp/breakout_break.wav"

typedef struct note {
    int midi;      
    double beats;
} note_t;

void init_breakout_sounds(void);
void play_sound(const char *path);
void start_music(void);
void stop_music(void);

#endif
