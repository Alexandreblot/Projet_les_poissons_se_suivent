#pragma once

#include <string>
#include <vector>
#include <SDL2/SDL_mixer.h>

// Charge tous les sons d'un dossier (mp3, ogg, wav, flac...) et en joue un au hasard.
// Le constructeur ouvre l'audio, le destructeur libère tout : rien d'autre à appeler.
class Sons {
public:
    Sons(const std::string& dossier);
    ~Sons();

    // Un objet Sons ne peut pas être copié (il possède les sons chargés)
    Sons(const Sons&) = delete;
    Sons& operator=(const Sons&) = delete;

    void jouerAleatoire();

private:
    std::vector<Mix_Chunk*> sons;
    bool audioOuvert = false;
};
