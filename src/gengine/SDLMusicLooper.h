#ifndef HEADER_SDLMUSICLOOPER_H
#define HEADER_SDLMUSICLOOPER_H

class Path;

#include "SDL2/SDL.h"
#include "SDL2_mixer/SDL_mixer.h"

/**
 * Playing music in a loop.
 */
class SDLMusicLooper {
    private:
    static const int META_FREQ = 22050;
    int m_volume;
    int m_position;

    Mix_Chunk *m_music;
    int m_startLoop, m_endLoop;

    private:
        void lookupLoopData(const Path &file);
        int framesToBytes(long frames) const;
        static void musicOutput(void *udata, Uint8 *stream, int length);

    public:
        SDLMusicLooper(const Path &file);
        virtual ~SDLMusicLooper();
        void setVolume(int volume);
        void start();
        void stop();
};


#endif
