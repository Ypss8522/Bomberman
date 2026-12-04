#pragma once
#include <string>
#include <vector>
#include <SFML/Audio/SoundStream.hpp>
#include "dr_mp3.h"

namespace bm {

// Stream de audio MP3 sobre sf::SoundStream usando dr_mp3 (SFML 2.6 no decodifica MP3 de serie).
class Mp3Stream final : public sf::SoundStream {
public:
    Mp3Stream() = default;
    ~Mp3Stream() override;

    Mp3Stream(const Mp3Stream&) = delete;
    Mp3Stream& operator=(const Mp3Stream&) = delete;

    bool openFromFile(const std::string& path);

private:
    bool onGetData(Chunk& data) override;
    void onSeek(sf::Time timeOffset) override;

    std::vector<unsigned char> data_;
    std::vector<sf::Int16> buffer_;
    drmp3 mp3_{};
    bool initialized_{false};
};

}  // namespace bm
