/**
 * @file coureurs.h
 * @brief Structures et constantes liees aux 43 voitures de la Piston Cup.
 *
 * L'ecurie Radiator Springs Racing aligne 4 voitures officielles (#95, #44,
 * #27, #51) conformement au reglement multi-voitures de la Piston Cup,
 * au milieu d'un peloton complet de 43 concurrents.
 */

#ifndef COUREURS_H
#define COUREURS_H

#include "difficulte.h"

/* ===== Constantes (preprocesseur) ===== */
#define NB_COUREURS          4    /**< Voitures de l'ecurie Radiator Springs */
#define NB_TOTAL_PILOTES    43    /**< Grille officielle Piston Cup (43)     */
#define NB_ADVERSAIRES      39    /**< 43 - 4 = 39 adversaires IA            */

#define MAX_NOM             32    /**< Longueur maximale d'un nom            */
#define MAX_NOM_MISSION     64    /**< Longueur maximale d'une mission       */
#define MAX_DEFAUT          64    /**< Longueur maximale du trait/defaut     */
#define MAX_TOURS           14    /**< Nombre max de tours (Legend + marge)  */

#define USURE_MAX          100    /**< Usure maximale avant abandon          */
#define CARBU_MAX          100    /**< Carburant maximal (%)                 */
#define STAT_MIN             1    /**< Valeur minimale d'une stat            */
#define STAT_MAX            10    /**< Valeur maximale d'une stat            */

/* ===== Etats psychologiques / mecaniques (inspiration Dispatch) ===== */
typedef enum {
    MENTAL_OK         = 0, /**< En pleine forme                         */
    MENTAL_PRESSION   = 1, /**< Sous pression (-2 mental/technique)     */
    MENTAL_SURCHAUFFE = 2  /**< Surchauffe (-2 toutes stats, usure +)   */
} EtatMental;

/* ===== Structure des statistiques ===== */

/**
 * @brief Profil de statistiques d'un coureur (1-10 par stat).
 */
typedef struct {
    int iVitesse;    /**< Performance en ligne droite         */
    int iEndurance;  /**< Resistance aux incidents mecaniques */
    int iTechnique;  /**< Maitrise des conditions difficiles  */
    int iMental;     /**< Resistance a la pression            */
} Stats;

/* ===== Structure d'un coureur de l'ecurie ===== */

/**
 * @brief Etat complet d'une voiture de l'ecurie Radiator Springs.
 */
typedef struct {
    char       sNom[MAX_NOM];            /**< Nom du pilote               */
    int        iNumero;                  /**< Numero de course            */
    Stats      stats;                    /**< Profil de statistiques      */
    int        iPosition;                /**< Position sur 43 (1 = 1er)   */
    int        iUsure;                   /**< Usure pneus 0-100           */
    int        iCarburant;               /**< Carburant restant 0-100     */
    int        bDisponible;              /**< 1=libre, 0=en mission       */
    int        iToursMissionRestants;    /**< Tours avant retour dispo    */
    char       sMission[MAX_NOM_MISSION];/**< Description mission actuelle*/
    char       sDefaut[MAX_DEFAUT];      /**< Trait / defaut specifique   */
    EtatMental etatMental;               /**< Etat mental actuel          */
    int        bAbandonne;               /**< 1 si voiture hors course    */
} Coureur;

/* ===== Structure d'un concurrent adverse (peloton des 43) ===== */

/**
 * @brief Voiture adverse sur la grille de 43 concurrents.
 */
typedef struct {
    char sNom[MAX_NOM];    /**< Nom du pilote rival           */
    int  iNumero;          /**< Numero de course              */
    int  iPosition;        /**< Position actuelle (1..43)     */
    int  iNiveau;          /**< Force IA (1-10)               */
    int  bRivalPrincipal;  /**< 1 si rival majeur (King, Chick...) */
} ConcurrentIA;

/* ===== Matrice de classement (critere : manipulation de matrice) ===== */

/**
 * @brief Historique du classement tour par tour des 4 voitures de l'ecurie.
 * Tableau 2D : iClassement[tour][coureur] = position (1..43).
 */
typedef struct {
    int iClassement[MAX_TOURS][NB_COUREURS]; /**< Matrice [tour][coureur] */
    int iTourActuel;                         /**< Tour courant            */
} Classement;

/* ===== Fonctions ===== */

void fInitialiserPeloton(Coureur coureurs[NB_COUREURS],
                         ConcurrentIA adversaires[NB_ADVERSAIRES],
                         NiveauDifficulte niveau);

void fDeplacerDansPeloton(Coureur coureurs[NB_COUREURS],
                          ConcurrentIA adversaires[NB_ADVERSAIRES],
                          int iIdxCoureur,
                          int iDelta);

void fSimulerTourPeloton(Coureur coureurs[NB_COUREURS],
                         ConcurrentIA adversaires[NB_ADVERSAIRES]);

void fEnregistrerClassement(Classement *classement,
                            Coureur coureurs[NB_COUREURS]);

void fMettreAJourDisponibilites(Coureur coureurs[NB_COUREURS]);

int fGetLeader(const Coureur coureurs[NB_COUREURS]);

const char *fNomEtatMental(EtatMental etat);

#endif /* COUREURS_H */
