#include "Requin.hpp"
#include "Poisson.hpp"
#include "Rocher.hpp"
#include "Reglages.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

// Ramène un angle entre -π et +π
static double ramener(double a) {
    while (a > M_PI)  a -= 2 * M_PI;
    while (a < -M_PI) a += 2 * M_PI;
    return a;
}

// ---------------------------------------------------------------------------
// Texture du requin : dessinée une seule fois, puis copiée (avec rotation)
// ---------------------------------------------------------------------------
struct TextureRequin {
    SDL_Texture* tex;
    int w, h;
    int cx, cy;   // centre du corps dans la texture
};

static TextureRequin& textureRequin(SDL_Renderer* renderer) {
    static TextureRequin t = { nullptr, 0, 0, 0, 0 };
    if (t.tex) return t;

    const int rx = 60;          // demi-longueur du corps
    const int ry = 24;          // demi-hauteur du corps
    const int queue = 45;       // longueur de la queue
    const int aileron = 20;     // hauteur de la nageoire dorsale

    t.w = queue + 2 * rx + 1;
    t.h = 2 * (ry + aileron) + 1;
    t.cx = queue + rx;
    t.cy = ry + aileron;
    t.tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, t.w, t.h);
    SDL_SetTextureBlendMode(t.tex, SDL_BLENDMODE_BLEND);

    SDL_Texture* ancienneCible = SDL_GetRenderTarget(renderer);
    SDL_SetRenderTarget(renderer, t.tex);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);

    // Nageoire dorsale (dessus) et nageoire du ventre (dessous)
    SDL_SetRenderDrawColor(renderer, 90, 110, 130, 255);
    for (int dx = -10; dx <= 15; dx++) {
        double corps = ry * std::sqrt(1.0 - (dx * dx) / static_cast<double>(rx * rx));
        int h = static_cast<int>(aileron * (15.0 - dx) / 25.0);
        SDL_RenderDrawLine(renderer, t.cx + dx, t.cy - static_cast<int>(corps),
                                     t.cx + dx, t.cy - static_cast<int>(corps) - h);
    }
    for (int dx = 5; dx <= 25; dx++) {
        double corps = ry * std::sqrt(1.0 - (dx * dx) / static_cast<double>(rx * rx));
        int h = static_cast<int>(12 * (25.0 - dx) / 20.0);
        SDL_RenderDrawLine(renderer, t.cx + dx, t.cy + static_cast<int>(corps),
                                     t.cx + dx, t.cy + static_cast<int>(corps) + h);
    }

    // Corps : dos gris-bleu, ventre clair
    for (int dy = -ry; dy <= ry; dy++) {
        int half = static_cast<int>(rx * std::sqrt(1.0 - static_cast<double>(dy * dy) / (ry * ry)));
        if (dy > ry / 3) SDL_SetRenderDrawColor(renderer, 210, 220, 230, 255);
        else             SDL_SetRenderDrawColor(renderer, 100, 120, 140, 255);
        SDL_RenderDrawLine(renderer, t.cx - half, t.cy + dy, t.cx + half, t.cy + dy);
    }

    // Queue (triangle)
    SDL_SetRenderDrawColor(renderer, 100, 120, 140, 255);
    for (int dx = 0; dx <= queue; dx++) {
        int h = dx * (ry + 6) / queue;
        SDL_RenderDrawLine(renderer, t.cx - rx - dx, t.cy - h, t.cx - rx - dx, t.cy + h);
    }

    // Œil
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_Rect oeil = { t.cx + rx * 6 / 10, t.cy - ry / 3, 3, 3 };
    SDL_RenderFillRect(renderer, &oeil);

    SDL_SetRenderTarget(renderer, ancienneCible);
    return t;
}

// ---------------------------------------------------------------------------

Requin::Requin(SDL_Renderer* renderer, double positionX, double positionY, double direction)
    : positionX(positionX), positionY(positionY), direction(direction),
      energie(reglages::requinEnergieDepart), renderer(renderer) {
    ageMax = reglages::requinAgeMin + rand() % reglages::requinAgeVariation;
}

void Requin::chasser(const Grille<Poisson>& poissons) {
    // Vie : on vieillit, on a faim
    age++;
    energie -= reglages::requinFaim;
    if (age >= ageMax || energie <= 0) {
        vivant = false;
        return;
    }

    // Poisson vivant le plus proche
    Poisson* cible = nullptr;
    double meilleure = reglages::requinVision;
    poissons.pourChaqueProche(positionX, positionY, reglages::requinVision, [&](Poisson& p) {
        if (!p.vivant) return;
        double dx = p.positionX - positionX;
        double dy = p.positionY - positionY;
        double dist = std::sqrt(dx * dx + dy * dy);
        if (dist < meilleure) {
            meilleure = dist;
            cible = &p;
        }
    });

    enChasse = (cible != nullptr);
    if (!cible) {
        // Pas de proie en vue : il se promène en tournant très légèrement
        direction += (rand() % 101 - 50) / 1000.0;
        return;
    }

    // Poursuite : il se tourne vers sa proie
    double dx = cible->positionX - positionX;
    double dy = cible->positionY - positionY;
    direction += ramener(std::atan2(dy, dx) - direction) * reglages::requinVirage;

    // Assez près : croc !
    if (meilleure < reglages::requinRayonManger) {
        cible->vivant = false;
        energie = std::min(reglages::energieMax, energie + reglages::requinGainProie);
        proiesMangees++;
        if (proiesMangees >= reglages::requinProiesParBebe) {
            proiesMangees = 0;
            bebeEnAttente = true;
        }
    }
}

void Requin::eviterRochers(const Grille<Rocher>& rochers, double rayonRocherMax) {
    const double tailleCorps = 14;    // distance entre le centre du requin et la surface du rocher
    const double margeVision = 45;
    const double vitesseVirage = 0.3;

    // 59 = 14 de corps + 45 de vision
    rochers.pourChaqueProche(positionX, positionY, rayonRocherMax + 59, [&](const Rocher& r) {
        double dx = positionX - r.positionX;
        double dy = positionY - r.positionY;
        double dist = std::sqrt(dx * dx + dy * dy);
        if (dist == 0) { dx = 1; dist = 1; }

        double limite = r.rayon + tailleCorps;
        if (dist > limite + margeVision) return;

        double angleFuite = std::atan2(dy, dx);
        double tangenteA = angleFuite + M_PI / 2;
        double tangenteB = angleFuite - M_PI / 2;
        double tangente = (std::fabs(ramener(tangenteA - direction)) < std::fabs(ramener(tangenteB - direction)))
                              ? tangenteA : tangenteB;

        if (dist < limite) {
            positionX = r.positionX + dx / dist * limite;
            positionY = r.positionY + dy / dist * limite;
            direction = tangente;
        } else {
            double force = 1.0 - (dist - limite) / margeVision;
            direction += ramener(tangente - direction) * force * vitesseVirage;
        }
    });
}

double Requin::facteurVitesse() const {
    double base = enChasse ? reglages::requinVitesseChasse : reglages::requinVitesseCroisiere;
    double faim = 1.0;
    if (energie < reglages::requinSeuilFaible) {
        double t = std::max(0.0, energie) / reglages::requinSeuilFaible;
        faim = reglages::vitesseMinFaim + (1.0 - reglages::vitesseMinFaim) * t;
    }
    return base * faim;
}

void Requin::updatePosition() {
    positionX += vitesse * std::cos(direction);
    positionY += vitesse * std::sin(direction);

    // Il ressort de l'autre côté de la fenêtre, comme les poissons
    int largeur, hauteur;
    SDL_GetRendererOutputSize(renderer, &largeur, &hauteur);
    const double marge = 60;
    if (positionX < -marge) positionX = largeur + marge;
    else if (positionX > largeur + marge) positionX = -marge;
    if (positionY < -marge) positionY = hauteur + marge;
    else if (positionY > hauteur + marge) positionY = -marge;
}

void Requin::dessiner() {
    TextureRequin& t = textureRequin(renderer);
    const double reduction = (Poisson::dezoom > 0) ? Poisson::dezoom : 1.0;

    // Un peu rosé quand il a faim
    if (energie < reglages::requinSeuilFaible) SDL_SetTextureColorMod(t.tex, 255, 170, 170);
    else                                        SDL_SetTextureColorMod(t.tex, 255, 255, 255);

    SDL_Rect dest = {
        static_cast<int>(positionX - t.cx / reduction),
        static_cast<int>(positionY - t.cy / reduction),
        std::max(1, static_cast<int>(t.w / reduction)),
        std::max(1, static_cast<int>(t.h / reduction))
    };
    SDL_Point centre = { static_cast<int>(t.cx / reduction), static_cast<int>(t.cy / reduction) };
    SDL_RenderCopyEx(renderer, t.tex, nullptr, &dest, direction * 180.0 / M_PI, &centre, SDL_FLIP_NONE);
}