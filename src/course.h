/**
 * @file course.h
 * @brief Moteur principal de la course (logique de jeu).
 *
 * Orchestre l'etat global de la course sur un peloton de 43 voitures,
 * l'affectation des coureurs (solo ou duo), l'approche tactique,
 * les defauts/etats mentaux et la progression tour par tour.
 */

#ifndef COURSE_H
#define COURSE_H

#include "coureurs.h"
#include "evenements.h"
#include "pitStop.h"
#include "difficulte.h"

/* ===== Codes retour ===== */
#define RESULTAT_SUCCES   2  /**< Succes complet : gain de places   */
#define RESULTAT_PARTIEL  1  /**< Resultat partiel : effet neutre   */
#define RESULTAT_ECHEC    0  /**< Echec : perte de places & malus   */

/* ===== Etat global de la course ===== */

/**
 * @brief Structure centrale representant l'etat complet de la course.
 */
typedef struct {
    Coureur          coureurs[NB_COUREURS];         /**< 4 voitures Radiator Springs */
    ConcurrentIA     adversaires[NB_ADVERSAIRES];   /**< 39 adversaires sur 43       */
    Classement       classement;                    /**< Matrice historique positions */
    FilePit          filePit;                       /**< File d'attente pit stop     */
    ListeEvenements *pListeEvts;                    /**< Tableau dynamique evenements*/
    Difficulte       difficulte;                    /**< Parametres de difficulte    */
    int              iTourActuel;                   /**< Tour courant (0-index)      */
    int              iIdxEvtActuel;                 /**< Index dans pListeEvts       */
    int              iScoreEquipe;                  /**< Score cumulatif de l'equipe */
    int              bCourseTerminee;               /**< 1 si la course est finie    */
    int              iAbandonsCourse;               /**< Nb de coureurs abandonnes   */
} EtatCourse;

/* ===== API ===== */

EtatCourse *fInitialiserCourse(NiveauDifficulte niveau);

int fAffecterCoureur(EtatCourse *pEtat,
                     int iIdxCoureur,
                     int iIdxSoutien,
                     ApprocheTactique approche);

int fCalculerResultat(const Coureur *pCoureur,
                      const Coureur *pSoutien,
                      const Evenement *pEvt,
                      const Difficulte *pDiff,
                      ApprocheTactique approche);

void fAppliquerEffets(EtatCourse *pEtat,
                      int iIdxCoureur,
                      int iIdxSoutien,
                      int iResultat,
                      const Evenement *pEvt,
                      ApprocheTactique approche);

void fPenaliserEvenementIgnore(EtatCourse *pEtat, const Evenement *pEvt);

void fAvancerTour(EtatCourse *pEtat);
int  fEstTerminee(const EtatCourse *pEtat);
void fLibererCourse(EtatCourse *pEtat);
int  fGetStatCle(const Coureur *pCoureur, const char *sStatCle);

#endif /* COURSE_H */
