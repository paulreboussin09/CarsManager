/**
 * @file difficulte.h
 * @brief Module de gestion des niveaux de difficulte.
 *
 * Definit les trois modes de jeu (Rookie, Pro, Legend) et leurs
 * parametres associes (nombre de tours, multiplicateur d'effets, seuil).
 */

#ifndef DIFFICULTE_H
#define DIFFICULTE_H

/* ===== Constantes de difficulte (preprocesseur) ===== */
#define TOURS_ROOKIE   5   /**< Nombre de tours en mode Rookie */
#define TOURS_PRO     10   /**< Nombre de tours en mode Pro    */
#define TOURS_LEGEND  12   /**< Nombre de tours en mode Legend */

#define MULTI_ROOKIE  0.7f /**< Multiplicateur malus Rookie  */
#define MULTI_PRO     1.0f /**< Multiplicateur malus Pro     */
#define MULTI_LEGEND  1.5f /**< Multiplicateur malus Legend  */

#define FREQ_ROOKIE   2    /**< Frequence evenements severes Rookie */
#define FREQ_PRO      3    /**< Frequence evenements severes Pro    */
#define FREQ_LEGEND   5    /**< Frequence evenements severes Legend */

#define BONUS_SEUIL_ROOKIE 0 /**< Modificateur de seuil Rookie */
#define BONUS_SEUIL_PRO    2 /**< Modificateur de seuil Pro    */
#define BONUS_SEUIL_LEGEND 4 /**< Modificateur de seuil Legend */

/* ===== Type enumere ===== */

/** Niveau de difficulte selectionnee par le joueur */
typedef enum {
    DIFFICULTE_ROOKIE  = 0,
    DIFFICULTE_PRO     = 1,
    DIFFICULTE_LEGEND  = 2
} NiveauDifficulte;

/* ===== Structure ===== */

/**
 * @brief Parametres complets d'une difficulte de jeu.
 */
typedef struct {
    NiveauDifficulte niveau;         /**< Niveau enum                  */
    int              iNbTours;       /**< Nombre de tours/evenements   */
    float            fMultiEffet;    /**< Multiplicateur effet negatif */
    int              iFreqAccident;  /**< Frequence accidents severes  */
    int              iBonusSeuil;    /**< Ajustement seuil de reussite */
    char             sNom[16];       /**< Nom affichable               */
    char             sDescription[128]; /**< Description courte        */
} Difficulte;

/* ===== API ===== */

/**
 * @brief Cree et initialise une structure Difficulte selon le niveau.
 * @param niveau Niveau choisi (DIFFICULTE_ROOKIE / PRO / LEGEND).
 * @return Structure Difficulte initialisee.
 */
Difficulte fCreerDifficulte(NiveauDifficulte niveau);

/**
 * @brief Retourne le nom affichable d'un niveau de difficulte.
 * @param niveau Niveau a nommer.
 * @return Chaine statique lisible.
 */
const char *fNomDifficulte(NiveauDifficulte niveau);

#endif /* DIFFICULTE_H */
