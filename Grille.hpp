#pragma once

#include <algorithm>
#include <vector>

// ---------------------------------------------------------------------------
// L'écran est découpé en cases carrées. Chaque objet est rangé dans sa case,
// puis on ne regarde que les cases proches au lieu de toute la liste.
// T doit avoir les membres positionX et positionY.
// ---------------------------------------------------------------------------
template <class T>
class Grille {
public:
    // À appeler à chaque image, et après tout ajout ou suppression dans la liste
    // (la grille garde des pointeurs vers les objets)
    void reconstruire(std::vector<T>& objets, int largeur, int hauteur) {
        colonnes = largeur / tailleCase + 1;
        lignes = hauteur / tailleCase + 1;
        cases.resize(colonnes * lignes);
        for (auto& c : cases) c.clear();

        for (T& o : objets) {
            cases[ligne(o.positionY) * colonnes + colonne(o.positionX)].push_back(&o);
        }
    }

    // Appelle action(objet) pour les objets des cases à moins de "rayon" de (x, y).
    // Certains sont un peu plus loin : il faut toujours vérifier la distance.
    template <class Action>
    void pourChaqueProche(double x, double y, double rayon, Action action) const {
        const double r = rayon + marge;
        const int c1 = colonne(x - r), c2 = colonne(x + r);
        const int l1 = ligne(y - r),   l2 = ligne(y + r);

        for (int l = l1; l <= l2; l++) {
            for (int c = c1; c <= c2; c++) {
                for (T* o : cases[l * colonnes + c]) action(*o);
            }
        }
    }

private:
    static constexpr int tailleCase = 50;    // côté d'une case, en pixels
    static constexpr double marge = 30;      // les objets bougent un peu après avoir été rangés

    int colonnes = 1, lignes = 1;
    std::vector<std::vector<T*>> cases;

    // Un objet hors de l'écran est rangé dans la case du bord
    int colonne(double x) const { return std::clamp(static_cast<int>(x) / tailleCase, 0, colonnes - 1); }
    int ligne(double y) const   { return std::clamp(static_cast<int>(y) / tailleCase, 0, lignes - 1); }
};
