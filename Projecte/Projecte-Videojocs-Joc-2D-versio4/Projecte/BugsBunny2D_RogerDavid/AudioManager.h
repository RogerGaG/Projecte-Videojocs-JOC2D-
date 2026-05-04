#pragma once
#include <string>
#include <unordered_map>
#include <atomic>

// miniaudio requiere esta macro en exactamente UN .cpp antes del include
// La ponemos en AudioManager.cpp, aquí solo declaramos el tipo opaco
struct ma_engine;
struct ma_sound;

class AudioManager
{
public:
    static AudioManager& instance()
    {
        static AudioManager A;
        return A;
    }

    void init();
    void shutdown();

    // Música (una sola pista en bucle)
    void playMusic(const std::string& file, bool loop = true);
    void stopMusic();
    void pauseMusic(bool paused);
    void setMusicVolume(float vol);   // 0.0 - 1.0

    // Efectos de sonido (se solapan sin problema)
    void playSFX(const std::string& file);

private:
    AudioManager() : engine(nullptr), music(nullptr) {}
    ~AudioManager() {}
   

    ma_engine* engine;
    ma_sound* music;
    std::atomic<bool> musicReady;
};