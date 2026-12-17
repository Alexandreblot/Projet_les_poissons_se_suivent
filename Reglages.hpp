#pragma once

// ---------------------------------------------------------------------------
// Tous les réglages de l'écosystème au même endroit : change les nombres ici
// pour équilibrer le jeu. (Les durées sont en "images", environ 60 par seconde.)
// ---------------------------------------------------------------------------
namespace reglages {

    inline constexpr double energieMax = 100;          // énergie maximale (poissons et requins)
    inline constexpr double vitesseMinFaim = 0.4;      // vitesse mini (en proportion) quand on est presque mort de faim

    // ---- Poissons ----
    inline constexpr double poissonFaim = 0.02;         // énergie perdue à chaque image
    inline constexpr double poissonSeuilFaible = 30;    // en dessous, le poisson ralentit
    inline constexpr double poissonSeuilPonte = 80;     // à partir de là, il peut se reproduire
    inline constexpr double poissonCoutPonte = 40;      // énergie donnée au bébé
    inline constexpr int    poissonRecharge = 300;      // images d'attente entre deux bébés
    inline constexpr int    poissonMax = 900;           // population maximale
    inline constexpr double gainAlgue = 25;             // énergie gagnée en mangeant une algue
    inline constexpr double vueAlgue = 90;              // distance à laquelle il repère une algue
    inline constexpr double rayonMangerAlgue = 12;      // distance pour la manger

    // ---- Algues ----
    inline constexpr int algueInitiales = 120;
    inline constexpr int algueMax = 250;
    inline constexpr int algueIntervalle = 2;           // une nouvelle algue toutes les N images

    // ---- Requins ----
    inline constexpr int    requinMax = 12;
    inline constexpr double requinEnergieDepart = 70;
    inline constexpr double requinFaim = 0.04;          // énergie perdue à chaque image
    inline constexpr double requinSeuilFaible = 30;     // en dessous, le requin ralentit
    inline constexpr double requinGainProie = 30;       // énergie gagnée par poisson mangé
    inline constexpr int    requinProiesParBebe = 3;    // poissons à manger pour faire un bébé
    inline constexpr double requinEnergieBebe = 50;     // énergie du bébé...
    inline constexpr double requinCoutBebe = 20;        // ... prise au parent
    inline constexpr int    requinAgeMin = 5400;        // mort de vieillesse entre 5400 et 9000 images
    inline constexpr int    requinAgeVariation = 3600;  // (1 min 30 à 2 min 30)
    inline constexpr double requinVision = 220;         // distance à laquelle il repère un poisson
    inline constexpr double requinRayonManger = 16;     // distance pour croquer
    inline constexpr double requinVirage = 0.12;        // agilité quand il poursuit
    inline constexpr double requinVitesseCroisiere = 1.1;   // x la vitesse des poissons
    inline constexpr double requinVitesseChasse = 1.6;      // x la vitesse des poissons (en poursuite)

    // ---- Peur des requins chez les poissons ----
    inline constexpr double rayonPeurRequin = 90;
    inline constexpr double accelerationFuiteRequin = 2.0;
}
