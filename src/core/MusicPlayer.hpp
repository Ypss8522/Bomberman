#pragma once
#include <memory>
#include <string>
#include "core/Mp3Stream.hpp"

namespace bm {

// Gestor de música de fondo para menú y escenarios.
class MusicPlayer {
public:
    MusicPlayer();

    void playMenu();
    void playStage(int stageNumber);
    void stop();

private:
    void playFile(const std::string& filename);

    std::string musicDir_;
    std::string currentFile_;
    std::unique_ptr<Mp3Stream> stream_;
};

}  // namespace bm
