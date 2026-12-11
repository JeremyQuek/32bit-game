#include <stdio.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <pthread.h>
#include <math.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <sys/wait.h>
#include <time.h>
#include "music.h"

extern char **environ;

#define SAMPLE_RATE 22050
#define SFX_MIN_GAP_MS 80
#define LEN(a) (int)(sizeof(a) / sizeof((a)[0]))

static const note_t breakout_notes[] = {
    {72,.5},{76,.5},{79,.5},{76,.5},{72,.5},{76,.5},{79,.5},{84,.5},
    {71,.5},{74,.5},{79,.5},{74,.5},{71,.5},{74,.5},{79,.5},{83,.5},
    {69,.5},{72,.5},{76,.5},{72,.5},{69,.5},{72,.5},{76,.5},{81,.5},
    {65,.5},{69,.5},{72,.5},{69,.5},{74,1},{71,1},
    {84,1},{83,.5},{81,.5},{79,1},{76,1},
    {77,.5},{76,.5},{74,.5},{72,.5},{74,2},
    {81,1},{79,.5},{77,.5},{76,1},{72,1},
    {74,.5},{76,.5},{74,.5},{71,.5},{72,2},
};

static const note_t bounce_notes[] = {{79,.5},{86,.5}};

static const note_t lose_notes[] = {
    {79,1},{78,1},{77,1},{76,2},{0,1},
    {72,.5},{71,.5},{67,.5},{64,.5},{60,3},
};

static const note_t break_notes[] = {{88,.5},{81,.5},{76,1}};

static pthread_t music_tid;
static _Atomic int music_on = 0;
static _Atomic pid_t music_pid = 0;

static int write_wav(const char *path, const note_t *notes, int n, double beat_sec, double amp) {
    uint32_t total = 0;
    for (int i=0;i<n;i++) total += (uint32_t)(notes[i].beats * beat_sec * SAMPLE_RATE);

    FILE *f = fopen(path, "wb");
    if (!f) return 0;

    uint32_t data_bytes = total * 2, u32;
    uint16_t u16;
    fwrite("RIFF", 1, 4, f); u32 = 36 + data_bytes;    fwrite(&u32, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); u32 = 16;             fwrite(&u32, 4, 1, f);
    u16 = 1;               fwrite(&u16, 2, 1, f);
    u16 = 1;               fwrite(&u16, 2, 1, f);
    u32 = SAMPLE_RATE;     fwrite(&u32, 4, 1, f);
    u32 = SAMPLE_RATE * 2; fwrite(&u32, 4, 1, f);
    u16 = 2;               fwrite(&u16, 2, 1, f);
    u16 = 16;              fwrite(&u16, 2, 1, f);
    fwrite("data", 1, 4, f); u32 = data_bytes;         fwrite(&u32, 4, 1, f);

    for (int i=0;i<n;i++) {
        int len = (int)(notes[i].beats * beat_sec * SAMPLE_RATE);
        double freq = notes[i].midi ? 440.0 * pow(2.0, (notes[i].midi - 69) / 12.0) : 0;
        for (int s=0;s<len;s++) {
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

void init_breakout_sounds(void) {
    write_wav(BREAKOUT_MUSIC_WAV, breakout_notes, LEN(breakout_notes), 0.3,  0.08);
    write_wav(SFX_BOUNCE,         bounce_notes,   LEN(bounce_notes),   0.08, 0.15);
    write_wav(SFX_LOSE,           lose_notes,     LEN(lose_notes),     0.25, 0.12);
    write_wav(SFX_BREAK,          break_notes,    LEN(break_notes),    0.05, 0.15);
}

void play_sound(const char *path) {
    static long long last_ms = 0;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    long long now_ms = ts.tv_sec * 1000LL + ts.tv_nsec / 1000000;
    if (now_ms - last_ms < SFX_MIN_GAP_MS) return;
    last_ms = now_ms;

    char cmd[256];
    snprintf(cmd, sizeof(cmd), "afplay '%s' >/dev/null 2>&1 &", path);
    system(cmd);
}

static void *music_loop(void *arg) {
    (void)arg;
    while (atomic_load(&music_on)) {
        pid_t pid;
        char *args[] = {"afplay", "-q", "1", BREAKOUT_MUSIC_WAV, NULL};
        if (posix_spawn(&pid, "/usr/bin/afplay", NULL, NULL, args, environ) != 0) break;
        atomic_store(&music_pid, pid);
        if (!atomic_load(&music_on)) kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
        atomic_store(&music_pid, 0);
    }
    return NULL;
}

void start_music(void) {
    atomic_store(&music_on, 1);
    pthread_create(&music_tid, NULL, music_loop, NULL);
}

void stop_music(void) {
    if (!atomic_exchange(&music_on, 0)) return;
    pid_t pid = atomic_load(&music_pid);
    if (pid > 0) kill(pid, SIGTERM);
    pthread_join(music_tid, NULL);
}
