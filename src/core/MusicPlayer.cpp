#include "core/MusicPlayer.hpp"
#include <cctype>
#include <filesystem>
#include <system_error>
#include "core/Config.hpp"
#include "core/Logger.hpp"

#ifndef BM_MUSIC_DIR
#define BM_MUSIC_DIR "musica"
#endif

namespace bm {

namespace {

std::string normalizeKey(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char ch : s) {
        if (std::isalnum(ch)) {
            out.push_back(static_cast<char>(std::tolower(ch)));
        }
    }
    return out;
}

}  // namespace

MusicPlayer::MusicPlayer() {
    std::error_code ec;
    if (std::filesystem::exists(std::filesystem::u8path(BM_MUSIC_DIR), ec)) {
        musicDir_ = BM_MUSIC_DIR;
    } else {
        musicDir_ = "musica";
    }
}

std::string MusicPlayer::findTrackFile(const std::string& normalizedKey) const {
    std::error_code ec;
    const std::filesystem::path dir = std::filesystem::u8path(musicDir_);
    if (!std::filesystem::exists(dir, ec)) return {};

    std::string prefixMatch;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec || !entry.is_regular_file(ec)) continue;
        const std::string ext = normalizeKey(entry.path().extension().u8string());
        if (ext != "mp3") continue;

        const std::string stem = normalizeKey(entry.path().stem().u8string());
        if (stem == normalizedKey) {
            return entry.path().u8string();
        }
        if (prefixMatch.empty() && stem.rfind(normalizedKey, 0) == 0) {
            prefixMatch = entry.path().u8string();
        }
    }
    return prefixMatch;
}

void MusicPlayer::playMenu() {
    std::string path = findTrackFile("musicamenu");
    if (path.empty()) {
        path = (std::filesystem::u8path(musicDir_) / std::filesystem::u8path("musica menu.mp3")).u8string();
    }
    playResolvedPath(path, cfg::kMusicVolume);
}

void MusicPlayer::playStage(int stageNumber) {
    std::string path = findTrackFile("escenario" + std::to_string(stageNumber));
    if (path.empty()) {
        path = findTrackFile("escenario1");
    }
    if (path.empty()) {
        path = (std::filesystem::u8path(musicDir_) / std::filesystem::u8path("escenario 1.mp3")).u8string();
    }
    playResolvedPath(path, cfg::kStageMusicVolume);
}

void MusicPlayer::update() {
    if (!currentPath_.empty() && stream_ && stream_->getStatus() == sf::SoundSource::Stopped) {
        stream_->setPlayingOffset(sf::Time::Zero);
        stream_->play();
    }
}

void MusicPlayer::stop() {
    if (stream_) {
        stream_->stop();
        stream_.reset();
    }
    currentPath_.clear();
}

void MusicPlayer::setMuted(bool muted) {
    muted_ = muted;
    if (stream_) stream_->setVolume(muted_ ? 0.f : targetVolume_);
}

void MusicPlayer::playResolvedPath(const std::string& fullPath, float volume) {
    targetVolume_ = volume;
    if (currentPath_ == fullPath && stream_ && stream_->getStatus() == sf::SoundSource::Playing) {
        stream_->setVolume(muted_ ? 0.f : targetVolume_);
        return;
    }

    stop();

    auto next = std::make_unique<Mp3Stream>();
    if (!next->openFromFile(fullPath)) {
        Logger::instance().warn("No se pudo reproducir la musica: " + fullPath);
        return;
    }

    next->setLoop(true);
    next->setVolume(muted_ ? 0.f : targetVolume_);
    next->play();
    stream_ = std::move(next);
    currentPath_ = fullPath;
    Logger::instance().info("Reproduciendo en bucle: " + fullPath);
}

}  // namespace bm
