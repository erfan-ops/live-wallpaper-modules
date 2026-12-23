#pragma once

#include <audio_decoder.hpp>
#include <wasapi_renderer.hpp>

#include <string>
#include <thread>
#include <atomic>
#include <vector>


class AudioPlayer
{
public:

    AudioPlayer(std::string path, double amplitude);

    ~AudioPlayer();

    AudioPlayer(const AudioPlayer&) = delete;
    AudioPlayer& operator=(const AudioPlayer&) = delete;
    AudioPlayer(AudioPlayer&&) = delete;
    AudioPlayer& operator=(AudioPlayer&&) = delete;

    bool initialize();

    void play();

    void stop();

    bool hasAudio() const;

private:

    void audioThreadFunc();

    static constexpr int SILENCE_CHUNK_FRAMES = 512;

    std::string  path_;
    double       amplitude_;

    AudioDecoder    decoder_;
    WASAPIRenderer  renderer_;

    std::thread        audioThread_;
    std::atomic<bool>  running_;
    std::atomic<bool>  initialized_;
};
