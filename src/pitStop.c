/**
 * @file pitStop.c
 * @brief Implementation de la file d'attente pit stop (liste chainee FIFO).
 *
 * Critere obligatoire : liste chainee avec malloc/free sur chaque noeud.
 */

#include "pitStop.h"
#include "logger.h"
#include <stdlib.h>  /* malloc, free */
#include <stdio.h>   /* sprintf      */

void fInitFilePit(FilePit *pFile)
{
    if (pFile == NULL) return;
    pFile->pTete   = NULL;
    pFile->pQueue  = NULL;
    pFile->iTaille = 0;
}

int fEnfileCoureur(FilePit *pFile, int iIndexCoureur, int iDuree)
{
    NoeudPit *pNoeud;
    char      sBuf[64];

    if (pFile == NULL) return 0;

    /* Allocation d'un nouveau noeud (critere liste chainee) */
    pNoeud = (NoeudPit *)malloc(sizeof(NoeudPit));
    if (pNoeud == NULL) {
        fLog(LOG_NIVEAU_ERREUR, "PitStop: malloc noeud echoue");
        return 0;
    }

    pNoeud->iIndexCoureur = iIndexCoureur;
    pNoeud->iDuree        = iDuree;
    pNoeud->pSuivant      = NULL;

    /* Enfiler en queue */
    if (pFile->pQueue == NULL) {
        pFile->pTete  = pNoeud;
        pFile->pQueue = pNoeud;
    } else {
        pFile->pQueue->pSuivant = pNoeud;
        pFile->pQueue           = pNoeud;
    }

    pFile->iTaille++;

    sprintf(sBuf, "PitStop: Coureur #%d enfile (duree %d tours)",
            iIndexCoureur, iDuree);
    fLog(LOG_NIVEAU_ACTION, sBuf);

    return 1;
}

int fDefileCoureur(FilePit *pFile)
{
    NoeudPit *pTemp;
    int       iIdx;
    char      sBuf[64];

    if (pFile == NULL || pFile->pTete == NULL) return -1;

    pTemp = pFile->pTete;
    iIdx  = pTemp->iIndexCoureur;

    pFile->pTete = pTemp->pSuivant;
    if (pFile->pTete == NULL) {
        pFile->pQueue = NULL;
    }

    free(pTemp);  /* Liberation du noeud (critere free) */
    pFile->iTaille--;

    sprintf(sBuf, "PitStop: Coureur #%d defilee", iIdx);
    fLog(LOG_NIVEAU_ACTION, sBuf);

    return iIdx;
}

int fFileVide(const FilePit *pFile)
{
    if (pFile == NULL) return 1;
    return (pFile->pTete == NULL);
}

void fDetruireFilePit(FilePit *pFile)
{
    NoeudPit *pCourant;
    NoeudPit *pSuivant;

    if (pFile == NULL) return;

    pCourant = pFile->pTete;
    while (pCourant != NULL) {
        pSuivant = pCourant->pSuivant;
        free(pCourant);
        pCourant = pSuivant;
    }

    pFile->pTete   = NULL;
    pFile->pQueue  = NULL;
    pFile->iTaille = 0;
}

void fLogFilePit(const FilePit *pFile)
{
    NoeudPit   *pCourant;
    int         i;
    char        sBuf[128];

    if (pFile == NULL) return;

    if (fFileVide(pFile)) {
        fLog(LOG_NIVEAU_INFO, "PitStop: file vide");
        return;
    }

    sprintf(sBuf, "PitStop: %d coureur(s) en attente :", pFile->iTaille);
    fLog(LOG_NIVEAU_INFO, sBuf);

    pCourant = pFile->pTete;
    i        = 1;
    while (pCourant != NULL) {
        sprintf(sBuf, "  [%d] Coureur idx=%d, duree=%d tours",
                i, pCourant->iIndexCoureur, pCourant->iDuree);
        fLog(LOG_NIVEAU_INFO, sBuf);
        pCourant = pCourant->pSuivant;
        i++;
    }
}
