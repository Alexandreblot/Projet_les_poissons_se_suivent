#pragma once

#include <vector>
#include <SDL2/SDL.h>
#include "Grille.hpp"

class Poisson;
class Rocher;

// Un requin : il chasse les poissons, grossit sa famille en mangeant,
// ralentit s'il a faim et meurt de faim ou de vieillesse.
class Requin {
public:
    Requin(SDL_Renderer* renderer, double positionX, double positionY, double direction);

    double positionX;
    double positionY;
    double direction;
    double vitesse = 3;
    double energie;
    int age = 0;
    int ageMax;
    int proiesMangees = 0;       // compteur vers le prochain bébé
    bool bebeEnAttente = false;  // vrai quand il a assez mangé : le main crée le bébé
    bool enChasse = false;       // vrai quand il poursuit un poisson
    bool vivant = true;

    // Vieillit, a faim, cherche le poisson le plus proche, le poursuit et le mange
    void chasser(const Grille<Poisson>& poissons);
    void eviterRochers(const Grille<Rocher>& rochers, double rayonRocherMax);
    double facteurVitesse() const;   // multiplicateur selon la faim et la poursuite
    void updatePosition();
    void dessiner();

private:
    SDL_Renderer* renderer;
};