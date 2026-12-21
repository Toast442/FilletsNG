/*
 * Copyright (C) 2010 Brian Raiter
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */
#include "SDLMusicLooper.h"

#include "Path.h"
#include "StringTool.h"
#include "Log.h"

#include <algorithm> // min(), max()
#include <string.h> //memset

//-----------------------------------------------------------------
/**
 * Initialize the player for a specific piece of music.
 */
    SDLMusicLooper::SDLMusicLooper(const Path &file)
: m_volume(MIX_MAX_VOLUME), m_position(0)
{
    m_music = Mix_LoadWAV(file.getNative().c_str());
    if (m_music) {
        lookupLoopData(file);
    }
    else {
        LOG_WARNING(ExInfo("cannot play music")
                .addInfo("music", file.getNative())
                .addInfo("Mix", Mix_GetError()));
    }
}
//-----------------------------------------------------------------
SDLMusicLooper::~SDLMusicLooper()
{
    stop();
    if (m_music) {
        Mix_FreeChunk(m_music);
    }
}
//-----------------------------------------------------------------
void
SDLMusicLooper::setVolume(int volume)
{
    m_volume = volume;
    if (m_volume > MIX_MAX_VOLUME) {
        m_volume = MIX_MAX_VOLUME;
    }
    else if (m_volume < 0) {
        m_volume = 0;
    }
}
//-----------------------------------------------------------------
void
SDLMusicLooper::start()
{
    if (m_music) {
        Mix_HookMusic(musicOutput, (void*)this);
    }
}
//-----------------------------------------------------------------
void
SDLMusicLooper::stop()
{
    Mix_HookMusic(NULL, NULL);
}
//-----------------------------------------------------------------
/**
 * Check for a loop associated with this filename. If not, then
 * loop over the entire chunk.
 *
 * In the original game, the music loop definitions were stored as metadata
 * inside the sampler chunk of the WAV files.
 * Now we store them in *.ogg.meta.
 *
 * File format:
 * loop_start
 * loop_end
 *
 * Positions are in sample frames at META_FREQ.
 */
void
SDLMusicLooper::lookupLoopData(const Path &file)
{
    m_startLoop = 0;
    m_endLoop = static_cast<int>(m_music->alen);

    std::string metafile = file.getNative() + ".meta";
    char buffer[1024];
    memset(buffer, 0, sizeof(buffer));
    FILE *meta = fopen(metafile.c_str(), "r");
    if(!meta) {
        return;
    }

    size_t numRead = fread(buffer, 1, sizeof(buffer) - 1, meta);
    fclose(meta);
    if (!numRead) {
        LOG_WARNING(ExInfo("unable to read music meta data")
                .addInfo("file", metafile));
        return;
    }

    StringTool::t_args lines = StringTool::split(buffer, '\n');
    if (lines.size() < 2) {
        LOG_WARNING(ExInfo("unrecognized music meta data format")
                .addInfo("file", metafile));
        return;
    }

    int startLoop = framesToBytes(strtol(lines[0].c_str(), NULL, 10));
    int endLoop = framesToBytes(strtol(lines[1].c_str(), NULL, 10));
    if (startLoop >= endLoop) {
        LOG_WARNING(ExInfo("invalid music loop")
                .addInfo("file", metafile)
                .addInfo("start", lines[0])
                .addInfo("end", lines[1]));
        return;
    }

    m_startLoop = startLoop;
    m_endLoop = endLoop;
    LOG_DEBUG(ExInfo("looping music")
            .addInfo("start", lines[0])
            .addInfo("end", lines[1]));
}
//-----------------------------------------------------------------
/**
 * Convert position in the meta file to a byte offset in the loaded music.
 * The offset is aligned to a whole sample frame and it is within the music.
 */
int
SDLMusicLooper::framesToBytes(long frames) const
{
    int freq = META_FREQ;
    int channels = 2;
    Uint16 fmt = AUDIO_S16SYS;
    Mix_QuerySpec(&freq, &fmt, &channels);

    Sint64 frameSize = SDL_AUDIO_BITSIZE(fmt) / 8 * channels;
    Sint64 bytes = static_cast<Sint64>(frames) * freq / META_FREQ * frameSize;
    Sint64 max = static_cast<Sint64>(m_music->alen);
    return static_cast<int>(std::max<Sint64>(0, std::min(bytes, max)));
}
//-----------------------------------------------------------------
/**
 * Callback function that provides the music data to the mixer.
 */
void
SDLMusicLooper::musicOutput(void *udata, Uint8 *stream, int length)
{
    SDLMusicLooper *that = (SDLMusicLooper*)udata;
    int n;

    memset(stream, 0, static_cast<size_t>(length));
    if (that->m_startLoop >= that->m_endLoop) {
        //NOTE: empty music
        return;
    }

    while (length >= that->m_endLoop - that->m_position) {
        n = that->m_endLoop - that->m_position;
        SDL_MixAudio(stream, that->m_music->abuf + that->m_position, static_cast<Uint32>(n),
                     that->m_volume);
        stream += n;
        length -= n;
        that->m_position = that->m_startLoop;
    }
    SDL_MixAudio(stream, that->m_music->abuf + that->m_position, static_cast<Uint32>(length),
                 that->m_volume);
    that->m_position += length;
}
