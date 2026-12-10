#include <stdio.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <pthread.h>
#include <math.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <sys/wait.h>
#include "music.h"

extern char **environ;

#define SAMPLE_RATE 22050

typedef struct note {
    int midi;      // 0 = rest
    double beats;
} note_t;

// Korobeiniki (traditional Russian folk song, the classic tetris theme)
static const note_t music_notes[] = {
    {76,1},{71,.5},{72,.5},{74,1},{72,.5},{71,.5},
    {69,1},{69,.5},{72,.5},{76,1},{74,.5},{72,.5},
    {71,1.5},{72,.5},{74,1},{76,1},
    {72,1},{69,1},{69,2},
    {0,.5},{74,1},{77,.5},{81,1},{79,.5},{77,.5},
    {76,1.5},{72,.5},{76,1},{74,.5},{72,.5},
    {71,1},{71,.5},{72,.5},{74,1},{76,1},
    {72,1},{69,1},{69,1},{0,1},
    {76,2},{72,2},{74,2},{71,2},
    {72,2},{69,2},{68,2},{71,1},{0,1},
    {76,2},{72,2},{74,2},{71,2},
    {72,1},{76,1},{81,2},{80,2},{0,2},
};
static const note_t rotate_notes[]   = {{84,.25}};
static const note_t land_notes[]     = {{45,.5}};
static const note_t clear_notes[]    = {{84,.5},{88,.5},{91,.5},{96,1}};
static const note_t gameover_notes[] = {{72,1},{67,1},{64,1},{60,3}};

#define LEN(a) (int)(sizeof(a) / sizeof((a)[0]))

static pthread_t music_tid;
static _Atomic int music_on = 0;
static _Atomic pid_t music_pid = 0;
static _Atomic int music_gravity = 50;   // gravity_timer the music tempo follows

// synthesise a square-wave melody into a 16-bit mono wav file
int write_wav(const char *path, const note_t *notes, int n, double beat_sec, double amp) {
    uint32_t total = 0;
    for (int i=0;i<n;i++) total += (uint32_t)(notes[i].beats * beat_sec * SAMPLE_RATE);

    FILE *f = fopen(path, "wb");
    if (!f) return 0;

    uint32_t data_bytes = total * 2, u32;
    uint16_t u16;
    fwrite("RIFF", 1, 4, f); u32 = 36 + data_bytes;    fwrite(&u32, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); u32 = 16;             fwrite(&u32, 4, 1, f);
    u16 = 1;               fwrite(&u16, 2, 1, f);      // PCM
    u16 = 1;               fwrite(&u16, 2, 1, f);      // mono
    u32 = SAMPLE_RATE;     fwrite(&u32, 4, 1, f);
    u32 = SAMPLE_RATE * 2; fwrite(&u32, 4, 1, f);      // byte rate
    u16 = 2;               fwrite(&u16, 2, 1, f);      // block align
    u16 = 16;              fwrite(&u16, 2, 1, f);      // bits per sample
    fwrite("data", 1, 4, f); u32 = data_bytes;         fwrite(&u32, 4, 1, f);

    for (int i=0;i<n;i++) {
        int len = (int)(notes[i].beats * beat_sec * SAMPLE_RATE);
        double freq = notes[i].midi ? 440.0 * pow(2.0, (notes[i].midi - 69) / 12.0) : 0;
        for (int s=0;s<len;s++) {
            // short fade at the end of each note so repeated notes stay distinct
            double env = s < len * 0.85 ? 1.0 : (double)(len - s) / (len * 0.15);
            double v = 0;
            if (freq > 0) v = (fmod(s * freq / SAMPLE_RATE, 1.0) < 0.5 ? 1 : -1) * amp * env;
            int16_t sample = (int16_t)(v * 32767);
            fwrite(&sample, 2, 1, f);
        }
    }
    fclose(f);
    return 1;
}

void init_sounds() {
    write_wav(MUSIC_WAV,    music_notes,    LEN(music_notes),    0.4,  0.08);
    write_wav(SFX_ROTATE,   rotate_notes,   LEN(rotate_notes),   0.2,  0.15);
    write_wav(SFX_LAND,     land_notes,     LEN(land_notes),     0.2,  0.2);
    write_wav(SFX_CLEAR,    clear_notes,    LEN(clear_notes),    0.12, 0.15);
    write_wav(SFX_GAMEOVER, gameover_notes, LEN(gameover_notes), 0.25, 0.15);
}

// fire-and-forget sound effect, doesn't block the game loop
void play_sound(const char *path) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "afplay '%s' >/dev/null 2>&1 &", path);
    system(cmd);
}

void *music_loop(void *arg) {
    while (atomic_load(&music_on)) {
        // 50 or above is normal speed, eases up to 2x at gravity_timer 5
        int g = atomic_load(&music_gravity);
        double t = (50.0 - g) / 45.0;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        double rate = 1.0 + t * t * t;
        char rate_str[16];
        snprintf(rate_str, sizeof(rate_str), "%.2f", rate);

        pid_t pid;
        char *args[] = {"afplay", "-r", rate_str, "-q", "1", MUSIC_WAV, NULL};
        if (posix_spawn(&pid, "/usr/bin/afplay", NULL, NULL, args, environ) != 0) break;
        atomic_store(&music_pid, pid);
        if (!atomic_load(&music_on)) kill(pid, SIGTERM);  // stopped while spawning
        waitpid(pid, NULL, 0);
        atomic_store(&music_pid, 0);
    }
    return NULL;
}

void set_music_speed(int gravity_timer) {
    atomic_store(&music_gravity, gravity_timer);
}

void start_music() {
    atomic_store(&music_on, 1);
    pthread_create(&music_tid, NULL, music_loop, NULL);
}

void stop_music() {
    atomic_store(&music_on, 0);
    pid_t pid = atomic_load(&music_pid);
    if (pid > 0) kill(pid, SIGTERM);
    pthread_join(music_tid, NULL);
}
