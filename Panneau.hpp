#pragma once

#include <algorithm>
#include <string>
#include <vector>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "Poisson.hpp"   // pour ParametresBanc

// ---------------------------------------------------------------------------
// Une barre de réglage horizontale qui modifie un paramètre (via un pointeur)
// ---------------------------------------------------------------------------
struct Slider {
    std::string nom;
    double* valeur;        // le paramètre que la barre modifie
    double vMin, vMax;
    SDL_Color couleur;
    SDL_Rect rail;

    double ratio() const { return (*valeur - vMin) / (vMax - vMin); }

    bool contient(int mx, int my) const {
        return mx >= rail.x - 8 && mx <= rail.x + rail.w + 8 &&
               my >= rail.y - 10 && my <= rail.y + rail.h + 10;
    }

    void regler(int mx) {
        double t = static_cast<double>(mx - rail.x) / rail.w;
        t = std::max(0.0, std::min(1.0, t));
        *valeur = vMin + t * (vMax - vMin);
    }

    void dessiner(SDL_Renderer* r) const {
        SDL_SetRenderDrawColor(r, 60, 60, 70, 255);
        SDL_RenderFillRect(r, &rail);

        SDL_Rect rempli = { rail.x, rail.y, static_cast<int>(ratio() * rail.w), rail.h };
        SDL_SetRenderDrawColor(r, couleur.r, couleur.g, couleur.b, 255);
        SDL_RenderFillRect(r, &rempli);

        SDL_Rect curseur = { rail.x + static_cast<int>(ratio() * rail.w) - 4, rail.y - 5, 8, rail.h + 10 };
        SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
        SDL_RenderFillRect(r, &curseur);
    }
};

// ---------------------------------------------------------------------------
// Le panneau de réglages à droite de la fenêtre (deux panneaux superposés)
// ---------------------------------------------------------------------------
class Panneau {
public:
    Panneau(SDL_Renderer* renderer, int largeurFenetre);
    ~Panneau();

    // Les barres gardent des pointeurs vers params et vitesse : on ne copie pas le panneau
    Panneau(const Panneau&) = delete;
    Panneau& operator=(const Panneau&) = delete;

    // Les valeurs réglées par les barres : à lire dans main
    ParametresBanc params;     // rayon de vision, poids, etc. (défini dans Poisson.hpp)
    double vitesse = 3;        // vitesse de tous les poissons

    // Compteurs affichés dans le troisième panneau : à mettre à jour dans main
    int nbPoissons = 0, nbRequins = 0, nbAlgues = 0;

    // À appeler pour chaque événement SDL.
    // Renvoie true si le panneau s'en est occupé (le main doit alors l'ignorer).
    bool gererEvenement(const SDL_Event& event);

    // À appeler à chaque frame, après avoir dessiné le reste
    void dessiner();

    // À appeler quand la fenêtre change de taille : recolle le panneau au bord droit
    void repositionner(int largeurFenetre);

private:
    SDL_Renderer* renderer;
    TTF_Font* police = nullptr;
    SDL_Rect panneauHaut;
    SDL_Rect panneauBas;
    SDL_Rect panneauStats;
    std::vector<Slider> sliders;
    int sliderActif = -1;      // indice de la barre qu'on tient (-1 = aucune)

    void ajouterSlider(const SDL_Rect& zone, int rang, const std::string& nom,
                       double* valeur, double vMin, double vMax, SDL_Color couleur);
    void dessinerTexte(const std::string& texte, int x, int y, SDL_Color couleur);
};
