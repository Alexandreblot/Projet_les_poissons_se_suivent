#pragma once

#include <SDL2/SDL.h>

// Une algue : elle ne bouge pas, les poissons la mangent pour reprendre de l'énergie.
class Algue {
public:
    Algue(SDL_Renderer* renderer, double positionX, double positionY);

    double positionX;
    double positionY;
    bool vivante = true;    // passe à false quand un poisson la mange

    void dessiner() const;

private:
    SDL_Renderer* renderer;
    double phase;           // décalage pour qu'elles ne ondulent pas toutes en même temps
};
