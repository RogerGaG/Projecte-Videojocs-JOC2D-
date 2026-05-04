#define MINIAUDIO_IMPLEMENTATION   // <-- solo aqui, una sola vez
#include "miniaudio.h"
#include "AudioManager.h"
#include <iostream>
#include <direct.h>

void AudioManager::init()
{
    musicReady = false;
    engine = new ma_engine();
    if (ma_engine_init(nullptr, engine) != MA_SUCCESS)
    {
        std::cout << "[Audio] ERROR inicialitzant el motor" << std::endl;
        delete engine;
        engine = nullptr;
    }
    music = nullptr;
}

void AudioManager::playMusic(const std::string& file, bool loop)
{
    if (!engine) return;

    stopMusic();   // stopMusic ya pone musicReady = false

    music = new ma_sound();
    ma_uint32 flags = MA_SOUND_FLAG_STREAM;
    ma_result result = ma_sound_init_from_file(engine, file.c_str(),
        flags, nullptr, nullptr, music);
    if (result != MA_SUCCESS)
    {
        std::cout << "[Audio] ERROR cargando: " << file << std::endl;
        delete music;
        music = nullptr;
        musicReady = false;
        return;
    }

    ma_sound_set_looping(music, loop ? MA_TRUE : MA_FALSE);
    ma_sound_start(music);
    musicReady = true;   // <-- solo true cuando está completamente inicializado
}

void AudioManager::stopMusic()
{
    musicReady = false;  // <-- primero bajar el flag
    if (!music) return;
    ma_sound_stop(music);
    ma_sound_uninit(music);
    delete music;
    music = nullptr;
}

void AudioManager::pauseMusic(bool paused)
{
    if (!musicReady || !music) return;   // <-- guard
    if (paused) ma_sound_stop(music);
    else        ma_sound_start(music);
}

void AudioManager::setMusicVolume(float vol)
{
    if (!musicReady || !music) return;   // <-- guard
    ma_sound_set_volume(music, vol);
}

void AudioManager::shutdown()
{
    stopMusic();
    if (engine)
    {
        ma_engine_uninit(engine);
        delete engine;
        engine = nullptr;
    }
}

void AudioManager::playSFX(const std::string& file)
{
    if (!engine) return;
    // ma_engine_play_sound dispara el sonido y se gestiona solo
    ma_engine_play_sound(engine, file.c_str(), nullptr);
}

