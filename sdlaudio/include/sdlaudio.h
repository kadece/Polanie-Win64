/*
 * Simple-SDL2-Audio
 *
 * Copyright 2016 Jake Besworth
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */

/*
 * audio.h
 *
 * All audio related functions go here
 *
 */
#ifndef SIMPLE_AUDIO_
#define SIMPLE_AUDIO_

// ////////////////////////////////
// /// Allegro compatible layer ///
// ////////////////////////////////

#define install_sound(a, b, c) SDLAudio_initAudio()

#define SAMPLE SDLAudio
#define load_sample(fn) SDLAudio_createAudio(fn, 0, SDL_MIX_MAXVOLUME)
#define load_wav load_sample
#define play_sample(sample, vol, pan, freq, loop) SDLAudio_playAudio(NULL, sample, loop, ((vol) * SDL_MIX_MAXVOLUME) / 256)
#define destroy_sample(sample) SDLAudio_freeAudio(sample)

#define allegro_error SDL_GetError()

// ////////////////////////////////

#ifdef __cplusplus
extern "C"
{
#endif

#include <SDL.h>

/*
 * Queue structure for all loaded sounds
 *
 */
typedef struct SDLAudio_sound
{
    uint32_t length;
    uint32_t lengthTrue;
    uint8_t * bufferTrue;
    uint8_t * buffer;
    uint8_t loop;
    uint8_t fade;
    uint8_t free;
    uint8_t volume;

    SDL_AudioSpec audio;

    struct SDLAudio_sound * next;
} SDLAudio;

/*
 * Create a Audio object
 *
 * @param filename      Filename for the WAVE file to load
 * @param loop          0 ends after playing once (sound), 1 repeats and fades when other music added (music)
 * @param volume        Volume, read playSound()
 *
 * @return returns a new Audio or NULL on failure, you must call freeAudio() on return Audio
 *
 */
SDLAudio * SDLAudio_createAudio(const char * filename, uint8_t loop, int volume);

/*
 * Frees as many chained Audios as given
 *
 * @param audio     Chain of sounds to free
 *
 */
void SDLAudio_freeAudio(SDLAudio * audio);

/*
 * Wrapper function for playMusic, playSound, playMusicFromMemory, playSoundFromMemory
 *
 * @param filename      Provide a filename to load WAV from, or NULL if using FromMemory
 * @param audio         Provide an Audio object if copying from memory, or NULL if using a filename
 * @param sound         1 if looping (music), 0 otherwise (sound)
 * @param volume        See playSound for explanation
 *
 */
SDLAudio *SDLAudio_playAudio(const char * filename, SDLAudio * audio, uint8_t loop, int volume);

/*
 * Play a wave file currently must be S16LE format 2 channel stereo
 *
 * @param filename      Filename to open, use getAbsolutePath
 * @param volume        Volume 0 - 128. SDL_MIX_MAXVOLUME constant for max volume
 *
 */
#define SDLAudio_playSound(filename, volume) SDLAudio_playAudio(filename, NULL, 0, volume)

/*
 * Plays a new music, only 1 at a time plays
 *
 * @param filename      Filename of the WAVE file to load
 * @param volume        Volume read playSound for moree
 *
 */
#define SDLAudio_playMusic(filename, volume) SDLAudio_playAudio(filename, NULL, 1, volume)

/*
 * Plays a sound from a createAudio object (clones), only 1 at a time plays
 * Advantage to this method is no more disk reads, only once, data is stored and constantly reused
 *
 * @param audio         Audio object to clone and use
 * @param volume        Volume read playSound for moree
 *
 */
#define SDLAudio_playSoundFromMemory(audio, volume) SDLAudio_playAudio(NULL, audio, 0, volume)

/*
 * Plays a music from a createAudio object (clones), only 1 at a time plays
 * Advantage to this method is no more disk reads, only once, data is stored and constantly reused
 *
 * @param audio         Audio object to clone and use
 * @param volume        Volume read playSound for moree
 *
 */
#define SDLAudio_playMusicFromMemory(audio, volume) SDLAudio_playAudio(NULL, audio, 1, volume)

/*
 * Free all audio related variables
 * Note, this needs to be run even if initAudio fails, because it frees the global audio device
 *
 */
void SDLAudio_endAudio(void);

/*
 * Initialize Audio Variable
 *
 * @return 0: Okay, else: error
 */
int SDLAudio_initAudio(void);

/*
 * Pause audio from playing
 *
 */
void SDLAudio_pauseAudio(void);

/*
 * Unpause audio from playing
 *
 */
void SDLAudio_unpauseAudio(void);


/*
 * Change volume
 *
 */
void SDLAudio_setVolume_2(SDLAudio *audio, int newVolume, char yRelativ);

#define SDLAudio_setVolume(audio, newVolume) SDLAudio_setVolume_2(audio, newVolume, 0)
#define SDLAudio_changeVolume(audio, newVolume) SDLAudio_setVolume_2(audio, newVolume, 1)

#ifdef __cplusplus
}
#endif

#endif
