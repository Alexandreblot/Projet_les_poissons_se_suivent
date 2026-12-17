#include "Panneau.hpp"
#include <cstdio>
#include <iostream>

// Vrai si le point (mx, my) est dans le rectangle r
static bool dans(const SDL_Rect& r, int mx, int my) {
    return mx >= r.x && mx <= r.x + r.w && my >= r.y && my <= r.y + r.h;
}

Panneau::Panneau(SDL_Renderer* renderer, int largeurFenetre) : renderer(renderer) {
    // ---- Police pour les textes ----
    // On essaie d'abord "police.ttf" (à mettre à côté de l'exécutable), puis des polices du système
    TTF_Init();
    const char* cheminsPolice[] = {
        "police.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",   // Linux (Debian/Ubuntu)
        "/System/Library/Fonts/Supplemental/Arial.ttf",      // macOS
        "C:/Windows/Fonts/arial.ttf"                         // Windows
    };
    for (const char* chemin : cheminsPolice) {
        police = TTF_OpenFont(chemin, 14);
        if (police) break;
    }
    if (!police) {
        std::cout << "Aucune police trouvee : " << TTF_GetError() << std::endl;
    }

    // ---- Deux panneaux superposés, collés au bord droit de la fenêtre ----
    const int panneauL = 220;
    const int panneauX = largeurFenetre - panneauL - 10;
    panneauHaut = { panneauX, 10, panneauL, 235 };
    panneauBas  = { panneauX, 10 + 235 + 10, panneauL, 185 };
    panneauStats = { panneauX, 10 + 235 + 10 + 185 + 10, panneauL, 90 };

    // ---- Les barres : zone, rang dans la zone, nom, paramètre, min, max, couleur ----
    // Panneau du haut : perception et mouvement
    ajouterSlider(panneauHaut, 0, "Rayon de vision",      &params.rayonVision,   20,   250, {255, 255, 255, 255});  // blanc
    ajouterSlider(panneauHaut, 1, "Distance de securite", &params.distanceMin,   5,    80,  {255, 100, 100, 255});  // rouge
    ajouterSlider(panneauHaut, 2, "Vitesse de virage",    &params.vitesseVirage, 0.01, 0.5, {100, 200, 255, 255});  // bleu
    ajouterSlider(panneauHaut, 3, "Vitesse des poissons", &vitesse,              0.5,  8,   {200, 120, 255, 255});  // violet

    // Panneau du bas : poids des trois règles
    ajouterSlider(panneauBas, 0, "Alignement", &params.poidsAlignement, 0, 3, {100, 255, 100, 255});  // vert
    ajouterSlider(panneauBas, 1, "Cohesion",   &params.poidsCohesion,   0, 3, {255, 220, 80,  255});  // jaune
    ajouterSlider(panneauBas, 2, "Separation", &params.poidsSeparation, 0, 5, {255, 150, 50,  255});  // orange
}

Panneau::~Panneau() {
    if (police) TTF_CloseFont(police);
    TTF_Quit();
}

void Panneau::ajouterSlider(const SDL_Rect& zone, int rang, const std::string& nom,
                            double* valeur, double vMin, double vMax, SDL_Color couleur) {
    // 55 pixels sous le haut du panneau (titre + texte), puis 50 pixels entre chaque barre
    SDL_Rect rail = { zone.x + 15, zone.y + 55 + rang * 50, zone.w - 30, 10 };
    sliders.push_back({ nom, valeur, vMin, vMax, couleur, rail });
}

bool Panneau::gererEvenement(const SDL_Event& event) {
    // Clic gauche : on attrape une barre, ou on clique dans le panneau (sans rien attraper)
    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        int mx = event.button.x, my = event.button.y;

        for (size_t i = 0; i < sliders.size(); i++) {
            if (sliders[i].contient(mx, my)) {
                sliderActif = static_cast<int>(i);
                sliders[i].regler(mx);
                return true;
            }
        }
        // Un clic dans le panneau est pour le panneau : le main ne doit pas créer d'obstacle
        return dans(panneauHaut, mx, my) || dans(panneauBas, mx, my) || dans(panneauStats, mx, my);
    }

    // On lâche la barre (le main doit aussi voir cet événement : on renvoie false)
    if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
        sliderActif = -1;
        return false;
    }

    // Mouvement de la souris pendant qu'on tient une barre
    if (event.type == SDL_MOUSEMOTION && sliderActif >= 0) {
        sliders[sliderActif].regler(event.motion.x);
        return true;
    }

    return false;
}

void Panneau::repositionner(int largeurFenetre) {
    const int nouveauX = largeurFenetre - panneauHaut.w - 10;
    const int decalage = nouveauX - panneauHaut.x;

    panneauHaut.x += decalage;
    panneauBas.x  += decalage;
    panneauStats.x += decalage;
    for (auto& s : sliders) {
        s.rail.x += decalage;
    }
}

void Panneau::dessinerTexte(const std::string& texte, int x, int y, SDL_Color couleur) {
    if (!police) return;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(police, texte.c_str(), couleur);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_Rect dest = { x, y, surf->w, surf->h };
    SDL_FreeSurface(surf);
    if (tex) {
        SDL_RenderCopy(renderer, tex, NULL, &dest);
        SDL_DestroyTexture(tex);
    }
}

void Panneau::dessiner() {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (const SDL_Rect* zone : { &panneauHaut, &panneauBas, &panneauStats }) {
        SDL_SetRenderDrawColor(renderer, 20, 20, 30, 200);   // fond sombre semi-transparent
        SDL_RenderFillRect(renderer, zone);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawRect(renderer, zone);                   // contour
    }

    dessinerTexte("Perception et mouvement", panneauHaut.x + 15, panneauHaut.y + 12, {255, 255, 255, 255});
    dessinerTexte("Poids des regles",        panneauBas.x + 15,  panneauBas.y + 12,  {255, 255, 255, 255});
    dessinerTexte("Ecosysteme",              panneauStats.x + 15, panneauStats.y + 10, {255, 255, 255, 255});
    char stats[64];
    std::snprintf(stats, sizeof(stats), "Poissons : %d", nbPoissons);
    dessinerTexte(stats, panneauStats.x + 15, panneauStats.y + 32, {255, 170, 80, 255});
    std::snprintf(stats, sizeof(stats), "Requins : %d", nbRequins);
    dessinerTexte(stats, panneauStats.x + 15, panneauStats.y + 50, {150, 180, 220, 255});
    std::snprintf(stats, sizeof(stats), "Algues : %d", nbAlgues);
    dessinerTexte(stats, panneauStats.x + 15, panneauStats.y + 68, {100, 220, 120, 255});

    for (const auto& s : sliders) {
        s.dessiner(renderer);

        // Texte au-dessus de la barre : nom du réglage et valeur actuelle
        char texte[64];
        std::snprintf(texte, sizeof(texte), "%s : %.2f", s.nom.c_str(), *s.valeur);
        dessinerTexte(texte, s.rail.x, s.rail.y - 26, s.couleur);
    }
}
