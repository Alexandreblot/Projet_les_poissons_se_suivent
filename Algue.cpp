#include "Algue.hpp"
#include <cmath>
#include <cstdlib>

Algue::Algue(SDL_Renderer* renderer, double positionX, double positionY)
    : positionX(positionX), positionY(positionY), renderer(renderer) {
    phase = (rand() % 628) / 100.0;
}

void Algue::dessiner() const {
    // Trois brins qui ondulent doucement
    const double t = SDL_GetTicks() / 700.0 + phase;
    const int bx = static_cast<int>(positionX);
    const int by = static_cast<int>(positionY);
    const int hauteurs[3] = { 10, 14, 9 };
    const int decalages[3] = { -3, 0, 3 };
    const int segments = 4;

    SDL_SetRenderDrawColor(renderer, 40, 160, 70, 255);
    for (int k = 0; k < 3; k++) {
        int px = bx + decalages[k];
        int py = by + 6;
        const int x0 = px, y0 = py;
        for (int s = 1; s <= segments; s++) {
            double f = static_cast<double>(s) / segments;
            int nx = x0 + static_cast<int>(std::sin(t + k + f * 2.0) * 3.0 * f);
            int ny = y0 - static_cast<int>(hauteurs[k] * f);
            SDL_RenderDrawLine(renderer, px, py, nx, ny);
            px = nx;
            py = ny;
        }
    }
}
