#include "Sons.hpp"
#include <cstdlib>
#include <filesystem>
#include <iostream>

Sons::Sons(const std::string& dossier) {
    Mix_Init(MIX_INIT_MP3 | MIX_INIT_OGG);   // active les décodeurs MP3 et OGG

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        std::cout << "Erreur ouverture audio : " << Mix_GetError() << std::endl;
        return;
    }
    audioOuvert = true;
    Mix_AllocateChannels(16);                // jusqu'à 16 sons en même temps

    namespace fs = std::filesystem;
    if (!fs::is_directory(dossier)) {
        std::cout << "Dossier introuvable : " << fs::absolute(dossier).string() << std::endl;
        return;
    }

    // On essaie tous les fichiers (sous-dossiers compris) : SDL_mixer regarde le contenu
    for (const auto& entree : fs::recursive_directory_iterator(dossier)) {
        if (!entree.is_regular_file()) continue;
        if (entree.path().filename().string()[0] == '.') continue;   // fichiers cachés

        Mix_Chunk* son = Mix_LoadWAV(entree.path().string().c_str());
        if (son) {
            sons.push_back(son);
            std::cout << "  son charge : " << entree.path().string() << std::endl;
        } else {
            std::cout << "Erreur chargement " << entree.path().string() << " : " << Mix_GetError() << std::endl;
        }
    }
    std::cout << sons.size() << " son(s) charge(s) depuis " << fs::absolute(dossier).string() << std::endl;
}

Sons::~Sons() {
    for (Mix_Chunk* son : sons) {
        Mix_FreeChunk(son);
    }
    if (audioOuvert) Mix_CloseAudio();
    Mix_Quit();
}

void Sons::jouerAleatoire() {
    if (!audioOuvert || sons.empty()) return;
    Mix_PlayChannel(-1, sons[rand() % sons.size()], 0);   // -1 = premier canal libre
}
