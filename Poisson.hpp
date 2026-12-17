#pragma once

#include <vector>
#include <SDL2/SDL.h>
#include <array>
#include <cmath>
#include "Grille.hpp"

// M_PI n'existe pas toujours (Windows) : on le définit si besoin
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct ParametresBanc {
    double rayonVision = 100;
    double distanceMin = 25;
    double vitesseVirage = 0.08;
    double poidsAlignement = 1.0;
    double poidsCohesion = 0.5;
    double poidsSeparation = 1.5;
};

class Rocher;
class Algue;

class Poisson {
public:
    Poisson(SDL_Renderer* renderer, double vitesse, double direction, double positionX = 0.0, double positionY = 0.0, double taille = 0.5);
    ~Poisson() = default;
    
    double vitesse;
    double direction;
    double positionX;
    double positionY;
    double taille;
    int nbVoisins = 0;

    // ---- Vie du poisson ----
    double energie = 60;     // 0 = mort de faim
    int recharge = 0;        // images à attendre avant de pouvoir se reproduire
    bool vivant = true;      // passe à false quand il est mangé ou mort de faim

    // Réduction de l'affichage des poissons (dézoom) : 1 = taille normale, 3 = 3 fois plus petits.
    // Réglé une fois par main ; ne change que le dessin, pas le comportement.
    static double dezoom;

    void dessiner();
    void updatePosition();
    void suivreBanc(const Grille<Poisson>& banc, const ParametresBanc& params);
    void eviterRochers(const std::vector<Rocher>& rochers);                   // liste entière (clics)
    void eviterRochers(const Grille<Rocher>& rochers, double rayonRocherMax);  // cases proches
    void fuir(double sourceX, double sourceY, double rayonPeur, double accelerationMax = 4);
    void chercherAlgues(const Grille<Algue>& algues);  // va vers l'algue la plus proche et la mange
    void metabolisme();                                // perd de l'énergie, meurt si elle tombe à 0
    double facteurVitesse() const;                     // ralentit quand il a faim
    bool pretAPondre() const;                          // assez d'énergie pour faire un bébé ?

private:
    SDL_Renderer* renderer;
    void handleCollisionWithWindowBounds();
    void eviterRocher(const Rocher& r);
};