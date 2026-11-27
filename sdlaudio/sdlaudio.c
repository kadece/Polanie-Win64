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
 *
 * Modified by Thomas Strasser
 *
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <SDL.h>

#include "sdlaudio.h"

/*
 * Native WAVE format
 *
 * On some GNU/Linux you can identify a files properties using:
 *      mplayer -identify music.wav
 *
 * On some GNU/Linux to convert any music to this or another specified format use:
 *      ffmpeg -i in.mp3 -acodec pcm_s16le -ac 2 -ar 48000 out.wav
 */
/* SDL_AudioFormat of files, such as s16 little endian */
#define AUDIO_FORMAT AUDIO_S16LSB

/* Frequency of the file */
#define AUDIO_FREQUENCY 48000

/* 1 mono, 2 stereo, 4 quad, 6 (5.1) */
#define AUDIO_CHANNELS 2

/* Specifies a unit of audio data to be used at a time. Must be a power of 2 */
#define AUDIO_SAMPLES 4096

/* Max number of sounds that can be in the audio queue at anytime, stops too much mixing */
#define AUDIO_MAX_SOUNDS 25

/* The rate at which the volume fades when musics transition. The higher number indicates music fading faster */
//#define AUDIO_MUSIC_FADE_VALUE 2
#define AUDIO_MUSIC_FADE_VALUE 255

/* Flags OR'd together, which specify how SDL should behave when a device cannot offer a specific feature
 * If flag is set, SDL will change the format in the actual audio file structure (as opposed to gDevice->want)
 *
 * Note: If you're having issues with Emscripten / EMCC play around with these flags
 *
 * 0                                    Allow no changes
 * SDL_AUDIO_ALLOW_FREQUENCY_CHANGE     Allow frequency changes (e.g. AUDIO_FREQUENCY is 48k, but allow files to play at 44.1k
 * SDL_AUDIO_ALLOW_FORMAT_CHANGE        Allow Format change (e.g. AUDIO_FORMAT may be S32LSB, but allow wave files of S16LSB to play)
 * SDL_AUDIO_ALLOW_CHANNELS_CHANGE      Allow any number of channels (e.g. AUDIO_CHANNELS being 2, allow actual 1)
 * SDL_AUDIO_ALLOW_ANY_CHANGE           Allow all changes above
 */
#define SDL_AUDIO_ALLOW_CHANGES SDL_AUDIO_ALLOW_ANY_CHANGE

/*
 * Definition for the game global sound device
 *
 */
typedef struct privateAudioDevice
{
    SDL_AudioSpec want;
    uint8_t audioEnabled;
} PrivateAudioDevice;

/* File scope variables to persist data */
static PrivateAudioDevice * gDevice = 0;
static uint32_t gSoundCount;

/*
 * Add a music to the queue, addAudio wrapper for music due to fade
 *
 * @param newAudio       New Audio to add
 *
 */
static void addMusic(SDLAudio * root, SDLAudio * newAudio);

/*
 * Add a sound to the end of the queue
 *
 * @param root           Root of queue
 * @param newAudio       New Audio to add
 *
 */
static void addAudio(SDLAudio * root, SDLAudio * newAudio);

/*
 * Audio callback function for OpenAudioDevice
 *
 * @param userdata      Points to linked list of sounds to play, first being a placeholder
 * @param stream        Stream to mix sound into
 * @param len           Length of sound to play
 *
 */
static void audioCallback(void * userdata, uint8_t * stream, int len);

int SDLAudio_initAudio(void)
{
    SDLAudio * global;

    if ( !gDevice ) { 
      gDevice = (PrivateAudioDevice *) calloc(1, sizeof(PrivateAudioDevice));
    }
    gSoundCount = 0;

    if(gDevice == NULL)
    {
        fprintf(stderr, "[%s: %d]Fatal Error: Memory c-allocation error\n", __FILE__, __LINE__);
        return -1;
    }

    gDevice->audioEnabled = 0;

    if(!(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO))
    {
        fprintf(stderr, "[%s: %d]Error: SDL_INIT_AUDIO not initialized\n", __FILE__, __LINE__);
        return -2;
    }

    SDL_memset(&(gDevice->want), 0, sizeof(gDevice->want));

    (gDevice->want).freq = AUDIO_FREQUENCY;
    (gDevice->want).format = AUDIO_FORMAT;
    (gDevice->want).channels = AUDIO_CHANNELS;
    (gDevice->want).samples = AUDIO_SAMPLES;
    (gDevice->want).callback = audioCallback;
    (gDevice->want).userdata = calloc(1, sizeof(SDLAudio));

    global = (SDLAudio *) (gDevice->want).userdata;

    if(global == NULL)
    {
        fprintf(stderr, "[%s: %d]Error: Memory allocation error\n", __FILE__, __LINE__);
        return -3;
    }

    global->buffer = NULL;
    global->next = NULL;

    /* want.userdata = newAudio; */
    //if(SDL_OpenAudio(&(gDevice->want), NULL) == -1)
    if(SDL_OpenAudio(&(gDevice->want), &(gDevice->want)) == -1)
    {
        fprintf(stderr, "[%s: %d]Warning: failed to open audio device: %s\n", __FILE__, __LINE__, SDL_GetError());
        return -4;
    }

    /* Set audio device enabled global flag */
    gDevice->audioEnabled = 1;

    /* Unpause active audio stream */
    SDLAudio_unpauseAudio();

    return 0;
}

void SDLAudio_endAudio(void)
{
    if(gDevice->audioEnabled)
    {
        SDLAudio_pauseAudio();

        SDLAudio_freeAudio((SDLAudio *) (gDevice->want).userdata);

        /* Close down audio */
        SDL_CloseAudio(); 
    }

    free(gDevice);
}

void SDLAudio_pauseAudio(void)
{
    if(gDevice->audioEnabled)
    {
        SDL_PauseAudio(1);
    }
}

void SDLAudio_unpauseAudio(void)
{
    if(gDevice->audioEnabled)
    {
        SDL_PauseAudio(0);
    }
}

void SDLAudio_freeAudio(SDLAudio * audio)
{
    SDLAudio * temp;

    while(audio != NULL)
    {
        switch(audio->free) {
          case 1: SDL_FreeWAV(audio->bufferTrue); break;
          case 2: free(audio->bufferTrue); break;
        }
        audio->free = 0;

        temp = audio;
        audio = audio->next;

        free(temp);
    }
}

SDLAudio * SDLAudio_createAudio(const char * filename, uint8_t loop, int volume)
{
#define CHECK(Expr, LastCmd) \
  if ( !(Expr) ) { \
    lastCmd = LastCmd; \
    goto Error1; \
  }
    int diff;
    char str[256];
    const char *lastCmd = 0;
    SDLAudio * newAudio = (SDLAudio *) calloc(1, sizeof(SDLAudio));

    *str = 0;
    if(newAudio == NULL)
    {
        fprintf(stderr, "[%s: %d]Error: Memory allocation error\n", __FILE__, __LINE__);
        return NULL;
    }

    if(filename == NULL)
    {
        fprintf(stderr, "[%s: %d]Warning: filename NULL: %s\n", __FILE__, __LINE__, filename);
        return NULL;
    }

    newAudio->next = NULL;
    newAudio->loop = loop;
    newAudio->fade = 0;
    newAudio->free = 1;
    newAudio->volume = volume;

    CHECK(SDL_LoadWAV(filename, &(newAudio->audio), &(newAudio->bufferTrue), &(newAudio->lengthTrue)) != NULL, "SDL_LoadWAV");

    diff  = (newAudio->audio.format != gDevice->want.format);
    diff |= (newAudio->audio.channels != gDevice->want.channels) << 1;
    diff |= (newAudio->audio.freq != gDevice->want.freq) << 2;

    // nur 44100 und 48000 => kein Unterschied
    if ( diff == 4 && abs(newAudio->audio.freq - gDevice->want.freq) == 3900 ) {
      diff = 0;
    }

    /*
    if ( newAudio->audio.format != gDevice->want.format
      || newAudio->audio.channels != gDevice->want.channels
      || newAudio->audio.freq != gDevice->want.freq
       ) {
    */
    if ( diff ) {
      SDL_AudioCVT cvt;

      sprintf(str, " Convert: in: F%d C%d R%d out: F%d C%d R%d,"
          , newAudio->audio.format, newAudio->audio.channels, newAudio->audio.freq
          , gDevice->want.format, gDevice->want.channels, gDevice->want.freq
          );

      CHECK(SDL_BuildAudioCVT(&cvt
          , newAudio->audio.format, newAudio->audio.channels, newAudio->audio.freq
          , gDevice->want.format, gDevice->want.channels, gDevice->want.freq
      ) == 1, "SDL_BuildAudioCVT");

      cvt.buf = (unsigned char *)malloc(newAudio->lengthTrue * cvt.len_mult);
      cvt.len = newAudio->lengthTrue;
      memcpy(cvt.buf, newAudio->bufferTrue, newAudio->lengthTrue);
      SDL_FreeWAV(newAudio->bufferTrue);

      CHECK(SDL_ConvertAudio(&cvt) == 0, "SDL_ConvertAudio");
      newAudio->bufferTrue = cvt.buf; 
      newAudio->lengthTrue = cvt.len * cvt.len_ratio; 
      newAudio->free = 2;
    }

    newAudio->buffer = newAudio->bufferTrue;
    newAudio->length = newAudio->lengthTrue;
    (newAudio->audio).callback = NULL;
    (newAudio->audio).userdata = NULL;

    return newAudio;

Error1:
   if ( newAudio ) {
     free(newAudio);
   }
   fprintf(stderr, "createAudio: %s: filename %s,%s error: %s\n", lastCmd, filename, str, SDL_GetError());
   return NULL;
#undef CHECK
}

SDLAudio *SDLAudio_playAudio(const char * filename, SDLAudio * audio, uint8_t loop, int volume)
{
    SDLAudio * newAudio = 0;

    /* Check if audio is enabled */
    if(!gDevice->audioEnabled)
    {
        return 0;
    }

    /* If sound, check if under max number of sounds allowed, else don't play */
    if(loop == 0)
    {
        if(gSoundCount >= AUDIO_MAX_SOUNDS)
        {
            return 0;
        }
        else
        {
            gSoundCount++;
        }
    }

    /* Load from filename or from Memory */
    if(filename != NULL)
    {
        /* Create new music sound with loop */
        newAudio = SDLAudio_createAudio(filename, loop, volume);
    }
    else if(audio != NULL)
    {
        newAudio = (SDLAudio *) malloc(sizeof(SDLAudio));

        if(newAudio == NULL)
        {
            fprintf(stderr, "[%s: %d]Fatal Error: Memory allocation error\n", __FILE__, __LINE__);
            return 0;
        }

        memcpy(newAudio, audio, sizeof(SDLAudio));

        newAudio->volume = volume;
        newAudio->loop = loop;
        newAudio->free = 0;
    }
    else
    {
        fprintf(stderr, "[%s: %d]Warning: filename and Audio parameters NULL\n", __FILE__, __LINE__);
        return 0;
    }

    /* Lock callback function */
    SDL_LockAudio();

    if(loop == 1)
    {
        addMusic((SDLAudio *) (gDevice->want).userdata, newAudio);
    }
    else
    {
        addAudio((SDLAudio *) (gDevice->want).userdata, newAudio);
    }

    SDL_UnlockAudio();

    return newAudio;
}

void SDLAudio_setVolume_2(SDLAudio *audio, int newVolume, char yRelativ)
{
    SDL_LockAudio();

    if ( yRelativ )
      audio->volume += newVolume;
    else
      audio->volume = newVolume;

    if ( audio->volume < 0 ) audio->volume = 0;
    if ( audio->volume > SDL_MIX_MAXVOLUME ) audio->volume = SDL_MIX_MAXVOLUME;

    SDL_UnlockAudio();
}

static void addMusic(SDLAudio * root, SDLAudio * newAudio)
{
    uint8_t musicFound = 0;
    SDLAudio * rootNext = root->next;

    /* Find any existing musics, 0, 1 or 2 and fade them out */
    while(rootNext != NULL)
    {
        /* Phase out any current music */
        if(rootNext->loop == 1 && rootNext->fade == 0)
        {
            if(musicFound)
            {
                rootNext->length = 0;
                rootNext->volume = 0;
            }

            rootNext->fade = 1;
        }
        /* Set flag to remove any queued up music in favour of new music */
        else if(rootNext->loop == 1 && rootNext->fade == 1)
        {
            musicFound = 1;
        }

        rootNext = rootNext->next;
    }

    addAudio(root, newAudio);
}

static void audioCallback(void * userdata, uint8_t * stream, int len)
{
    SDLAudio * audio = (SDLAudio *) userdata;
    SDLAudio * previous = audio;
    int tempLength;
    uint8_t music = 0;

    /* Silence the main buffer */
    SDL_memset(stream, 0, len);

    /* First one is place holder */
    audio = audio->next;

    while(audio != NULL)
    {
        if(audio->length > 0)
        {
            if(audio->fade == 1 && audio->loop == 1)
            {
                music = 1;

                if(audio->volume > 0)
                {
                    if(audio->volume - AUDIO_MUSIC_FADE_VALUE < 0)
                    {
                        audio->volume = 0;
                    }
                    else
                    {
                        audio->volume -= AUDIO_MUSIC_FADE_VALUE;
                    }
                }
                else
                {
                    audio->length = 0;
                }
            }

            if(music && audio->loop == 1 && audio->fade == 0)
            {
                tempLength = 0;
            }
            else
            {
                tempLength = ((uint32_t) len > audio->length) ? audio->length : (uint32_t) len;
            }

            //SDL_MixAudioFormat(stream, audio->buffer, AUDIO_FORMAT, tempLength, audio->volume);
            SDL_MixAudio(stream, audio->buffer, tempLength, audio->volume);

            audio->buffer += tempLength;
            audio->length -= tempLength;

            previous = audio;
            audio = audio->next;
        }
        else if(audio->loop == 1 && audio->fade == 0)
        {
            audio->buffer = audio->bufferTrue;
            audio->length = audio->lengthTrue;
        }
        else
        {
            previous->next = audio->next;

            if(audio->loop == 0)
            {
                gSoundCount--;
            }

            audio->next = NULL;
            SDLAudio_freeAudio(audio);

            audio = previous->next;
        }
    }
}

static void addAudio(SDLAudio * root, SDLAudio * newAudio)
{
    if(root == NULL)
    {
        return;
    }

    while(root->next != NULL)
    {
        root = root->next;
    }

    root->next = newAudio;
}
