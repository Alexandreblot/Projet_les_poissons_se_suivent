#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "SDL.hpp"
#include "Poisson.hpp"
#include "Rocher.hpp"
#include "Sons.hpp"
#include "Panneau.hpp"
#include "Algue.hpp"
#include "Requin.hpp"
#include "Reglages.hpp"

int main(int argc, char* argv[]) {
    srand(static_cast<unsigned>(time(nullptr)));

    SDL_Renderer* render = initialisation();

    // ---- Images ----
    IMG_Init(IMG_INIT_JPG | IMG_INIT_PNG);
    SDL_Texture* fond = IMG_LoadTexture(render, "fond_marin1.jpg");
    if (!fond) {
        std::cout << "Erreur chargement image : " << IMG_GetError() << std::endl;
    }
    SDL_Texture* imageRocher = IMG_LoadTexture(render, "rocher2.png");
    if (!imageRocher) {
        std::cout << "Erreur chargement image rocher : " << IMG_GetError() << std::endl;
    }

    int largeur, hauteur;
    SDL_GetRendererOutputSize(render, &largeur, &hauteur);

    // ---- Dézoom : poissons et rochers sont affichés 3 fois plus petits ----
    // (1 = taille d'origine, 2 = deux fois plus petits...) Change juste ce nombre.
    const double dezoom = 3.0;
    Poisson::dezoom = dezoom;

    // ---- Sons (dossier "sons") et panneau de réglages ----
    Sons sons("sons");
    Panneau panneau(render, largeur);

    // ---- Rochers ----
    const int nombreRochers = 30;
    const int rayonMin = 10;            // taille minimale (demi-largeur)
    const int rayonMax = 100;           // taille maximale
    std::vector<Rocher> rochers;
    for (int i = 0; i < nombreRochers; i++) {
        double rayon = (rayonMin + rand() % (rayonMax - rayonMin + 1)) / dezoom;
        double x = rand() % largeur;
        double y = rand() % hauteur;
        rochers.emplace_back(render, imageRocher, x, y, rayon);
    }

    // ---- Obstacles créés par les clics de souris ----
    const double rayonClic = 10;        // taille de la zone qui repousse les poissons
    const Uint32 dureeClic = 100;       // durée de vie en millisecondes
    const double rayonPeur = 150;       // distance à partir de laquelle les poissons paniquent
    bool boutonEnfonce = false;         // vrai tant que le bouton gauche est maintenu
    std::vector<Rocher> clics;          // obstacles temporaires (ils n'ont pas d'image)
    std::vector<Uint32> finClics;       // instant où chaque obstacle disparaît

    // Dessine un cercle blanc pour voir où l'on a cliqué
    auto dessinerCercle = [&](int cx, int cy, int r) {
        SDL_SetRenderDrawColor(render, 255, 255, 255, 255);
        for (int i = 0; i < 90; i++) {
            double a = i * 2 * M_PI / 90;
            SDL_RenderDrawPoint(render, cx + static_cast<int>(r * std::cos(a)),
                                        cy + static_cast<int>(r * std::sin(a)));
        }
    };

    // ---- Poissons ----
    int nombrePoissons = 700;
    std::vector<Poisson> poissons;
    for (int i = 0; i < nombrePoissons; i++) {
        if (i % 40 == 0) {
            poissons.emplace_back(render, 3, rand() % 360, rand() % largeur, rand() % hauteur, 2);
        } else {
            poissons.emplace_back(render, 3, rand() % 360, rand() % largeur, rand() % hauteur, 0.75);
        }
        poissons.back().energie = 40 + rand() % 31;   // chacun démarre avec 40 à 70 d'énergie
    }

    // ---- Algues : elles repoussent toutes seules, loin des rochers ----
    std::vector<Algue> algues;
    int compteurAlgues = 0;
    auto positionLibre = [&](double& x, double& y) {
        for (int essai = 0; essai < 10; essai++) {
            x = rand() % largeur;
            y = rand() % hauteur;
            bool libre = true;
            for (const auto& r : rochers) {
                if (std::hypot(x - r.positionX, y - r.positionY) < r.rayon + 5) { libre = false; break; }
            }
            if (libre) return;
        }
    };
    for (int i = 0; i < reglages::algueInitiales; i++) {
        double x, y;
        positionLibre(x, y);
        algues.emplace_back(render, x, y);
    }

    // ---- Requins (clic molette pour en ajouter un à la souris) ----
    const int nombreRequins = 5;
    std::vector<Requin> requins;
    for (int i = 0; i < nombreRequins; i++) {
        requins.emplace_back(render, rand() % largeur, rand() % hauteur, (rand() % 628) / 100.0);
    }

    // ---- Grilles : une par type d'objet à détecter ----
    Grille<Poisson> grillePoissons;
    Grille<Rocher> grilleRochers;
    Grille<Algue> grilleAlgues;
    const double rayonRocherMax = rayonMax / dezoom;

    // ---- Boucle principale ----
    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) running = false;

            // F11 : bascule entre plein écran et fenêtre
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_F11) {
                SDL_Window* fenetre = SDL_RenderGetWindow(render);
                bool pleinEcran = (SDL_GetWindowFlags(fenetre) & SDL_WINDOW_FULLSCREEN) != 0;
                SDL_SetWindowFullscreen(fenetre, pleinEcran ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
            }

            // La fenêtre change de taille : le panneau se recolle au bord droit
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                int nouvelleLargeur, nouvelleHauteur;
                SDL_GetRendererOutputSize(render, &nouvelleLargeur, &nouvelleHauteur);
                panneau.repositionner(nouvelleLargeur);
            }

            // Le panneau s'occupe de ses barres : si l'événement est pour lui, on passe au suivant
            if (panneau.gererEvenement(event)) continue;

            // Clic gauche : obstacle temporaire qui fait fuir les poissons
            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                clics.emplace_back(render, nullptr, event.button.x, event.button.y, rayonClic);
                finClics.push_back(SDL_GetTicks() + dureeClic);
                boutonEnfonce = true;
            }
            if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
                boutonEnfonce = false;
            }

            // Clic droit : on ajoute un rocher permanent de taille aléatoire + un son
            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_RIGHT) {
                double rayon = (rayonMin + rand() % (rayonMax - rayonMin + 1)) / dezoom;
                rochers.emplace_back(render, imageRocher, event.button.x, event.button.y, rayon);
                sons.jouerAleatoire();

                const Rocher& nouveau = rochers.back();
                algues.erase(std::remove_if(algues.begin(), algues.end(), [&](const Algue& a) {
                    return std::hypot(a.positionX - nouveau.positionX, a.positionY - nouveau.positionY) < nouveau.rayon + 5;
                }), algues.end());
            }

            // Clic molette : un requin apparaît à la souris
            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_MIDDLE) {
                if (static_cast<int>(requins.size()) < reglages::requinMax) {
                    requins.emplace_back(render, event.button.x, event.button.y, (rand() % 628) / 100.0);
                }
            }
        }

        SDL_RenderCopy(render, fond, NULL, NULL);

        // Une nouvelle algue de temps en temps (jusqu'au maximum)
        if (++compteurAlgues >= reglages::algueIntervalle && static_cast<int>(algues.size()) < reglages::algueMax) {
            compteurAlgues = 0;
            double x, y;
            positionLibre(x, y);
            algues.emplace_back(render, x, y);
        }

        for (const auto& a : algues) {
            a.dessiner();
        }

        for (auto& r : rochers) {
            r.dessiner();
        }

        // Bouton maintenu : le dernier obstacle suit la souris et ne disparaît pas
        if (boutonEnfonce && !clics.empty()) {
            int mx, my;
            SDL_GetMouseState(&mx, &my);
            clics.back().positionX = mx;
            clics.back().positionY = my;
            finClics.back() = SDL_GetTicks() + dureeClic;
        }

        // On supprime les obstacles de clic expirés, puis on affiche les autres
        for (size_t i = clics.size(); i-- > 0;) {
            if (SDL_GetTicks() >= finClics[i]) {
                clics.erase(clics.begin() + i);
                finClics.erase(finClics.begin() + i);
            }
        }
        for (auto& c : clics) {
            dessinerCercle(static_cast<int>(c.positionX), static_cast<int>(c.positionY), static_cast<int>(c.rayon));
        }

        // ---- Rangement dans les cases ----
        int largeurEcran, hauteurEcran;
        SDL_GetRendererOutputSize(render, &largeurEcran, &hauteurEcran);
        grillePoissons.reconstruire(poissons, largeurEcran, hauteurEcran);
        grilleRochers.reconstruire(rochers, largeurEcran, hauteurEcran);
        grilleAlgues.reconstruire(algues, largeurEcran, hauteurEcran);

        // ---- Poissons ----
        std::vector<Poisson> bebes;
        for (auto& p : poissons) {
            p.suivreBanc(grillePoissons, panneau.params);
            p.chercherAlgues(grilleAlgues);
            p.eviterRochers(grilleRochers, rayonRocherMax);
            p.eviterRochers(clics);
            for (auto& c : clics) {
                p.fuir(c.positionX, c.positionY, rayonPeur);
            }
            for (auto& s : requins) {
                p.fuir(s.positionX, s.positionY, reglages::rayonPeurRequin, reglages::accelerationFuiteRequin);
            }
            p.vitesse = panneau.vitesse * p.facteurVitesse();   // affamé = plus lent
            p.updatePosition();
            p.metabolisme();
            p.dessiner();

            // Assez d'énergie (grâce aux algues) : un bébé poisson naît
            if (p.pretAPondre() && static_cast<int>(poissons.size() + bebes.size()) < reglages::poissonMax) {
                p.energie -= reglages::poissonCoutPonte;
                p.recharge = reglages::poissonRecharge;
                bebes.emplace_back(render, 3, (rand() % 628) / 100.0, p.positionX, p.positionY, 0.5);
                bebes.back().energie = reglages::poissonCoutPonte;
            }
        }
        poissons.insert(poissons.end(), bebes.begin(), bebes.end());

        // ---- Requins ----
        std::vector<Requin> bebesRequins;
        // Les poissons ont bougé et des bébés ont été ajoutés : on les range à nouveau
        grillePoissons.reconstruire(poissons, largeurEcran, hauteurEcran);
        for (auto& s : requins) {
            s.chasser(grillePoissons);
            s.eviterRochers(grilleRochers, rayonRocherMax);
            s.vitesse = panneau.vitesse * s.facteurVitesse();
            s.updatePosition();
            s.dessiner();

            // Il a mangé assez de poissons : un bébé requin naît
            if (s.bebeEnAttente) {
                s.bebeEnAttente = false;
                if (static_cast<int>(requins.size() + bebesRequins.size()) < reglages::requinMax) {
                    s.energie -= reglages::requinCoutBebe;
                    bebesRequins.emplace_back(render, s.positionX, s.positionY, (rand() % 628) / 100.0);
                    bebesRequins.back().energie = reglages::requinEnergieBebe;
                }
            }
        }
        requins.insert(requins.end(), bebesRequins.begin(), bebesRequins.end());

        // ---- Nettoyage : poissons mangés ou morts de faim, requins morts, algues mangées ----
        poissons.erase(std::remove_if(poissons.begin(), poissons.end(),
                       [](const Poisson& p) { return !p.vivant; }), poissons.end());
        requins.erase(std::remove_if(requins.begin(), requins.end(),
                      [](const Requin& r) { return !r.vivant; }), requins.end());
        algues.erase(std::remove_if(algues.begin(), algues.end(),
                     [](const Algue& a) { return !a.vivante; }), algues.end());

        panneau.nbPoissons = static_cast<int>(poissons.size());
        panneau.nbRequins = static_cast<int>(requins.size());
        panneau.nbAlgues = static_cast<int>(algues.size());

        panneau.dessiner();   // par-dessus tout le reste

        SDL_RenderPresent(render);
        SDL_Delay(16);
    }

    SDL_DestroyTexture(imageRocher);
    SDL_DestroyTexture(fond);
    IMG_Quit();
    return 0;   // sons et panneau se libèrent tout seuls (destructeurs)
}