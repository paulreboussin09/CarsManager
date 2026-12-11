/**
 * @file evenements.h
 * @brief Module de gestion des evenements de course (tableau dynamique).
 *
 * Les evenements sont stockes dans un tableau dynamique alloue avec malloc/realloc.
 * Inspire de Dispatch : certains tours declenchent des appels doubles (priorisation),
 * et certains evenements majeurs permettent d'envoyer un duo de coequipiers.
 */

#ifndef EVENEMENTS_H
#define EVENEMENTS_H

/* ===== Constantes ===== */
#define CAPACITE_INITIALE_EVTS 8    /**< Capacite initiale du tableau     */
#define MAX_DESC_EVT          256   /**< Taille max description evenement */
#define MAX_STAT_CLE           16   /**< Taille max nom de la stat cle    */

/* ===== Types d'evenements ===== */

/**
 * @brief Type enumere des evenements possibles en course.
 */
typedef enum {
    EVT_PIT_STOP_PNEU  = 0, /**< Pit stop pneus urgent          */
    EVT_PIT_STOP_CARBU = 1, /**< Pit stop carburant             */
    EVT_DRAPEAU_ROUGE  = 2, /**< Drapeau rouge / Safety Car     */
    EVT_DEPASSEMENT    = 3, /**< Opportunite depassement peloton*/
    EVT_METEO          = 4, /**< Pluie soudaine                 */
    EVT_ACCROCHAGE     = 5, /**< Accrochage avec Chick Hicks    */
    EVT_MECANIQUE      = 6, /**< Panne mecanique                */
    EVT_STRATEGIE      = 7  /**< Decision d'equipe (Duo permis) */
} TypeEvenement;

#define NB_TYPES_EVENEMENTS 8 /**< Nombre de types d'evenements */

/* ===== Approche tactique (Motorsport Manager) ===== */

typedef enum {
    APPROCHE_PRUDENT   = 0, /**< Faible risque, petit gain   */
    APPROCHE_EQUILIBRE = 1, /**< Risque et gain standards    */
    APPROCHE_AGRESSIF  = 2  /**< Haut risque, gros gain      */
} ApprocheTactique;

/* ===== Structure d'un evenement ===== */

/**
 * @brief Evenement survenant pendant la course.
 */
typedef struct {
    TypeEvenement type;                  /**< Type de l'evenement         */
    char          sDescription[MAX_DESC_EVT]; /**< Texte affiche au joueur*/
    char          sStatCle[MAX_STAT_CLE];     /**< Stat cle ("vitesse",...)*/
    int           iDifficulte;           /**< Seuil de difficulte 1-5     */
    int           iTour;                 /**< Tour de survenance          */
    int           bResolu;               /**< 1=resolu, 0=en attente      */
    int           bAutoriseDuo;          /**< 1 si soutien coequipier OK  */
    int           bEstSecondaire;        /**< 1 si appel secondaire tour  */
    int           iDureeMission;         /**< Tours d'indisponibilite     */
    int           iBonusPlaces;          /**< Places gagnees sur 43       */
    int           iMalusPlaces;          /**< Places perdues sur 43       */
} Evenement;

/* ===== Tableau dynamique d'evenements ===== */

/**
 * @brief Conteneur dynamique pour la liste des evenements de course.
 */
typedef struct {
    Evenement *pEvenements; /**< Tableau alloue dynamiquement    */
    int        iNb;         /**< Nombre d'evenements             */
    int        iCapacite;   /**< Capacite allouee                */
} ListeEvenements;

/* ===== API ===== */

ListeEvenements *fCreerListeEvenements(int iCapaciteInitiale);
int fAjouterEvenement(ListeEvenements *pListe, Evenement evt);
Evenement fGenererEvenement(int iTour, int iFreqSevere, int bSecondaire);
void fGenererCourse(ListeEvenements *pListe, int iNbTours, int iFreqSevere);
void fLibererListeEvenements(ListeEvenements *pListe);

const char *fNomTypeEvenement(TypeEvenement type);
const char *fStatCleEvenement(TypeEvenement type);
const char *fNomApproche(ApprocheTactique approche);

#endif /* EVENEMENTS_H */
