/**
 * @file pitStop.h
 * @brief File d'attente des pit stops (liste chainee FIFO).
 *
 * Critere obligatoire : utilisation d'une liste chainee (file/queue).
 * Les coureurs envoyees aux stands sont enfilee et traitees dans l'ordre.
 */

#ifndef PIT_STOP_H
#define PIT_STOP_H

/* ===== Noeud de la file chainee ===== */

/**
 * @brief Noeud d'un coureur en attente aux stands.
 */
typedef struct NoeudPit {
    int              iIndexCoureur; /**< Indice dans le tableau coureurs */
    int              iDuree;        /**< Duree du pit stop (en tours)    */
    struct NoeudPit *pSuivant;      /**< Lien vers le noeud suivant      */
} NoeudPit;

/* ===== File FIFO ===== */

/**
 * @brief File d'attente chainee des pit stops.
 */
typedef struct {
    NoeudPit *pTete;  /**< Premier element de la file (a sortir en 1er) */
    NoeudPit *pQueue; /**< Dernier element ajoute                        */
    int       iTaille;/**< Nombre de coureurs dans la file               */
} FilePit;

/* ===== API ===== */

/**
 * @brief Initialise une file vide.
 * @param pFile Pointeur vers la file a initialiser.
 */
void fInitFilePit(FilePit *pFile);

/**
 * @brief Enfile un coureur en fin de file (malloc d'un noeud).
 * @param pFile         File cible.
 * @param iIndexCoureur Indice du coureur dans le tableau.
 * @param iDuree        Duree d'immobilisation (tours).
 * @return 1 si succes, 0 si echec (malloc).
 */
int fEnfileCoureur(FilePit *pFile, int iIndexCoureur, int iDuree);

/**
 * @brief Retire et retourne l'index du prochain coureur (free du noeud).
 * @param pFile File source.
 * @return Indice du coureur sorti, -1 si file vide.
 */
int fDefileCoureur(FilePit *pFile);

/**
 * @brief Teste si la file est vide.
 * @param pFile File a tester.
 * @return 1 si vide, 0 sinon.
 */
int fFileVide(const FilePit *pFile);

/**
 * @brief Libere tous les noeuds de la file (free).
 * @param pFile File a vider et liberer.
 */
void fDetruireFilePit(FilePit *pFile);

/**
 * @brief Affiche dans le log le contenu de la file.
 * @param pFile File a afficher.
 */
void fLogFilePit(const FilePit *pFile);

#endif /* PIT_STOP_H */
