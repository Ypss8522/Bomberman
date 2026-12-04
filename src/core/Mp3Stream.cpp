#define DR_MP3_IMPLEMENTATION
#include "core/Mp3Stream.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>

namespace bm {

namespace {
constexpr drmp3_uint64 kChunkFrames = 4096;
}  // namespace

Mp3Stream::~Mp3Stream() {
    stop();
    if (initialized_) {
        drmp3_uninit(&mp3_);
        initialized_ = false;
    }
}

bool Mp3Stream::openFromFile(const std::string& path) {
    stop();
    if (initialized_) {
        drmp3_uninit(&mp3_);
        initialized_ = false;
    }
    data_.clear();
    buffer_.clear();

    const std::filesystem::path fsPath = std::filesystem::u8path(path);
    std::ifstream file(fsPath, std::ios::binary | std::ios::ate);
    if (!file) return false;

    const std::streamsize size = file.tellg();
    if (size <= 0) return false;

    data_.resize(static_cast<std::size_t>(size));
    file.seekg(0, std::ios::beg);
    if (!file.read(reinterpret_cast<char*>(data_.data()), size)) {
        data_.clear();
        return false;
    }

    if (!drmp3_init_memory(&mp3_, data_.data(), data_.size(), nullptr)) {
        data_.clear();
        return false;
    }

    initialized_ = true;
    buffer_.resize(static_cast<std::size_t>(kChunkFrames) * static_cast<std::size_t>(mp3_.channels));
    initialize(static_cast<unsigned int>(mp3_.channels), static_cast<unsigned int>(mp3_.sampleRate));
    return true;
}

bool Mp3Stream::onGetData(Chunk& data) {
    if (!initialized_) return false;
    const drmp3_uint64 frames = drmp3_read_pcm_frames_s16(&mp3_, kChunkFrames, buffer_.data());
    if (frames == 0) return false;

    data.samples = buffer_.data();
    data.sampleCount = static_cast<std::size_t>(frames) * static_cast<std::size_t>(mp3_.channels);
    return true;
}

void Mp3Stream::onSeek(sf::Time timeOffset) {
    if (!initialized_) return;
    const double target = std::max(0.0, static_cast<double>(timeOffset.asSeconds()));
    const auto frame = static_cast<drmp3_uint64>(target * static_cast<double>(mp3_.sampleRate));
    if (frame == 0) {
        if (!drmp3_seek_to_pcm_frame(&mp3_, 0)) {
            drmp3_uninit(&mp3_);
            initialized_ = (drmp3_init_memory(&mp3_, data_.data(), data_.size(), nullptr) != 0);
        }
        return;
    }
    drmp3_seek_to_pcm_frame(&mp3_, frame);
}

}  // namespace bm
