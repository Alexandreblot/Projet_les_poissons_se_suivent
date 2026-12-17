#include <SDL2/SDL.h>
#include <iostream>
#include "SDL.hpp"

SDL_Renderer* initialisation() {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    SDL_Init(SDL_INIT_EVERYTHING);

    // Images et textures lissées quand elles sont réduites (dézoom) : meilleur rendu
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");

    // Taille de la fenêtre : 90 % de la zone utilisable de l'écran (hors barre des tâches),
    // pour que la barre de titre (avec la croix) et le panneau restent visibles.
    int largeur = 1280, hauteur = 720;   // valeurs par défaut si la zone est introuvable
    SDL_Rect zone;
    if (SDL_GetDisplayUsableBounds(0, &zone) == 0) {
        largeur = zone.w * 9 / 10;
        hauteur = zone.h * 9 / 10;
    }

    // Fenêtre centrée, agrandissable (bouton « agrandir » actif) et ouverte en grand.
    // Si on la réduit ensuite, elle reprend la taille de départ.
    window = SDL_CreateWindow("Les poissons se suivent",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              largeur, hauteur,
                              SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED);
    SDL_PumpEvents();   // laisse la fenêtre prendre sa taille agrandie avant de créer le rendu
    renderer = SDL_CreateRenderer(window, -1, 0);

    return renderer;
}

void loop(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawPoint(renderer, 320, 240);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

void afficherImage(SDL_Renderer* renderer, SDL_Texture* texture, SDL_Rect rect) {
    SDL_RenderCopy(renderer, texture, NULL, &rect);
}

void deplacerImage(int &x, int &y, int vitesse) {
    const Uint8* keys = SDL_GetKeyboardState(NULL); // Récupère les touches du clavier entrée
    if (keys[SDL_SCANCODE_RIGHT]) x += vitesse;
    if (keys[SDL_SCANCODE_LEFT])  x -= vitesse;
    if (keys[SDL_SCANCODE_UP])    y -= vitesse;
    if (keys[SDL_SCANCODE_DOWN])  y += vitesse;
}
