#ifndef BRICK_AUDIO_H
#define BRICK_AUDIO_H
typedef enum { S_SELECT, S_EAT, S_LEVEL, S_CRASH, S_START } Sound;
void audio_init(void);
void audio_settings(int sound_on, int music_on);
void audio_play(Sound sound);
void audio_close(void);
#endif
