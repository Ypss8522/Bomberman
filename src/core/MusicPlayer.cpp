#include "core/MusicPlayer.hpp"
#include <filesystem>
#include "core/Config.hpp"
#include "core/Logger.hpp"

#ifndef BM_MUSIC_DIR
#define BM_MUSIC_DIR "musica"
#endif

namespace bm {

MusicPlayer::MusicPlayer() {
    if (std::filesystem::exists(std::filesystem::u8path(BM_MUSIC_DIR))) {
        musicDir_ = BM_MUSIC_DIR;
    } else {
        musicDir_ = "musica";
    }
}

void MusicPlayer::playMenu() {
    playFile("musica menu.mp3");
}

void MusicPlayer::playStage(int stageNumber) {
    const std::string specific = "escenario " + std::to_string(stageNumber) + ".mp3";
    const std::filesystem::path full = std::filesystem::u8path(musicDir_) / std::filesystem::u8path(specific);
    if (std::filesystem::exists(full)) {
        playFile(specific);
    } else {
        playFile("escenario 1.mp3");
    }
}

void MusicPlayer::stop() {
    if (stream_) {
        stream_->stop();
        stream_.reset();
    }
    currentFile_.clear();
}

void MusicPlayer::playFile(const std::string& filename) {
    if (currentFile_ == filename && stream_ && stream_->getStatus() == sf::SoundSource::Playing) {
        return;
    }

    stop();

    const std::filesystem::path full = std::filesystem::u8path(musicDir_) / std::filesystem::u8path(filename);
    auto next = std::make_unique<Mp3Stream>();
    if (!next->openFromFile(full.u8string())) {
        Logger::instance().warn("No se pudo reproducir la musica: " + full.u8string());
        return;
    }

    next->setLoop(true);
    next->setVolume(cfg::kMusicVolume);
    next->play();
    stream_ = std::move(next);
    currentFile_ = filename;
}

}  // namespace bm
