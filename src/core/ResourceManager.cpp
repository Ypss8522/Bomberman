#include "core/ResourceManager.hpp"
#include "core/Exceptions.hpp"
#include "core/Logger.hpp"

#ifndef BM_ASSETS_DIR
#define BM_ASSETS_DIR "assets"
#endif

namespace bm {

ResourceManager::ResourceManager() {
    const std::string assets = BM_ASSETS_DIR;

    try {
        loadFont({assets + "/fonts/main.ttf",
                  "C:/Windows/Fonts/segoeui.ttf",
                  "C:/Windows/Fonts/arial.ttf",
                  "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
                  "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                  "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
                  "/usr/share/fonts/TTF/DejaVuSans.ttf",
                  "/System/Library/Fonts/Supplemental/Arial.ttf",
                  "/Library/Fonts/Arial.ttf"});
    } catch (const ResourceException& e) {
        Logger::instance().warn(std::string(e.what()) +
                                " -> el juego se vera sin textos. Copia un .ttf en assets/fonts/main.ttf");
    }

    try {
        loadLogo(assets + "/images/unsa_logo.png");
    } catch (const ResourceException& e) {
        Logger::instance().info(std::string(e.what()) + " -> se usa el escudo dibujado por codigo.");
    }
}

void ResourceManager::loadFont(const std::vector<std::string>& candidates) {
    font_.emplace();
    for (const auto& path : candidates) {
        if (font_->loadFromFile(path)) {
            Logger::instance().info("Fuente cargada: " + path);
            return;
        }
    }
    font_.reset();
    throw ResourceException("No se encontro ninguna fuente");
}

void ResourceManager::loadLogo(const std::string& path) {
    logo_.emplace();
    if (!logo_->loadFromFile(path)) {
        logo_.reset();
        throw ResourceException("No se encontro el logo: " + path);
    }
    logo_->setSmooth(true);
    Logger::instance().info("Logo cargado: " + path);
}

}  // namespace bm
