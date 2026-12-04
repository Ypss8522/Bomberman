#pragma once
#include <memory>
#include <string>
#include "core/Config.hpp"
#include "core/Mp3Stream.hpp"

namespace bm {

// Gestor de música de fondo en bucle continuo para menú y cada escenario.
class MusicPlayer {
public:
    MusicPlayer();

    void playMenu();
    void playStage(int stageNumber);
    void update();
    void stop();
    void setMuted(bool muted);
    bool isMuted() const { return muted_; }

private:
    std::string findTrackFile(const std::string& normalizedKey) const;
    void playResolvedPath(const std::string& fullPath, float volume);

    std::string musicDir_;
    std::string currentPath_;
    std::unique_ptr<Mp3Stream> stream_;
    float targetVolume_{cfg::kMusicVolume};
    bool muted_{false};
};

}  // namespace bm
