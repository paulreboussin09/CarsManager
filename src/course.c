/**
 * @file course.c
 * @brief Implementation du moteur principal de la course (43 voitures, Dispatch).
 */

#include "course.h"
#include "coureurs.h"
#include "evenements.h"
#include "pitStop.h"
#include "difficulte.h"
#include "stringManager.h"
#include "logger.h"
#include <stdlib.h>  /* malloc, free, rand, srand */
#include <time.h>    /* time */
#include <stdio.h>   /* sprintf */

/* ===== Initialisation ===== */

EtatCourse *fInitialiserCourse(NiveauDifficulte niveau)
{
    EtatCourse *pEtat;

    srand((unsigned int)time(NULL));

    pEtat = (EtatCourse *)malloc(sizeof(EtatCourse));
    if (pEtat == NULL) return NULL;

    pEtat->difficulte = fCreerDifficulte(niveau);

    /* Initialiser les 43 voitures (4 equipe + 39 IA) */
    fInitialiserPeloton(pEtat->coureurs, pEtat->adversaires, niveau);

    pEtat->classement.iTourActuel = 0;
    fInitFilePit(&pEtat->filePit);

    pEtat->pListeEvts = fCreerListeEvenements(CAPACITE_INITIALE_EVTS);
    if (pEtat->pListeEvts == NULL) {
        free(pEtat);
        return NULL;
    }

    fGenererCourse(pEtat->pListeEvts,
                   pEtat->difficulte.iNbTours,
                   pEtat->difficulte.iFreqAccident);

    pEtat->iTourActuel     = 0;
    pEtat->iIdxEvtActuel   = 0;
    pEtat->iScoreEquipe    = 0;
    pEtat->bCourseTerminee = 0;
    pEtat->iAbandonsCourse = 0;

    return pEtat;
}

/* ===== Utilitaire : stat cle ===== */

int fGetStatCle(const Coureur *pCoureur, const char *sStatCle)
{
    if (pCoureur == NULL || sStatCle == NULL) return 1;

    if (fCompareString(sStatCle, "vitesse") == 0)   return pCoureur->stats.iVitesse;
    if (fCompareString(sStatCle, "endurance") == 0) return pCoureur->stats.iEndurance;
    if (fCompareString(sStatCle, "technique") == 0) return pCoureur->stats.iTechnique;
    if (fCompareString(sStatCle, "mental") == 0)    return pCoureur->stats.iMental;

    return pCoureur->stats.iVitesse;
}

/* ===== Calcul du resultat (re-equilibre + Dispatch synergies/defauts) ===== */

int fCalculerResultat(const Coureur *pCoureur,
                      const Coureur *pSoutien,
                      const Evenement *pEvt,
                      const Difficulte *pDiff,
                      ApprocheTactique approche)
{
    int iStat;
    int iModificateur = 0;
    int iJet;
    int iSeuil;

    if (pCoureur == NULL || pEvt == NULL || pDiff == NULL) return RESULTAT_ECHEC;

    iStat = fGetStatCle(pCoureur, pEvt->sStatCle);

    /* 1. Etat mental du pilote */
    if (pCoureur->etatMental == MENTAL_PRESSION ||
        pCoureur->etatMental == MENTAL_SURCHAUFFE) {
        iModificateur -= 2;
    }

    /* 2. Defauts et forces specifiques des personnages Cars */
    if (pCoureur->iNumero == 44) { /* Lewis Hamilton */
        if (pEvt->type == EVT_METEO)       iModificateur += 2;
        if (pEvt->type == EVT_DEPASSEMENT) iModificateur -= 1;
    } else if (pCoureur->iNumero == 51) { /* Cruz Ramirez */
        if (pEvt->type == EVT_ACCROCHAGE)  iModificateur -= 2;
    } else if (pCoureur->iNumero == 27) { /* Francesco Bernoulli */
        if (pEvt->type == EVT_MECANIQUE || pEvt->type == EVT_PIT_STOP_CARBU) {
            iModificateur -= 1;
        }
    }

    /* 3. Synergies ou clash d'ego en Duo (inspiration Dispatch) */
    if (pSoutien != NULL) {
        if ((pCoureur->iNumero == 95 && pSoutien->iNumero == 51) ||
            (pCoureur->iNumero == 51 && pSoutien->iNumero == 95)) {
            /* Flash + Cruz : synergie mentor/eleve */
            iModificateur += 3;
        } else if ((pCoureur->iNumero == 95 && pSoutien->iNumero == 27) ||
                   (pCoureur->iNumero == 27 && pSoutien->iNumero == 95)) {
            /* Flash + Francesco : clash d'ego */
            iModificateur -= 2;
        } else {
            iModificateur += 1;
        }
    }

    /* 4. Approche tactique (Prudent / Equilibre / Agressif) */
    if (approche == APPROCHE_PRUDENT) {
        iModificateur += 2;
    } else if (approche == APPROCHE_AGRESSIF) {
        iModificateur -= 2;
    }

    /* 5. Jet final vs Seuil reel */
    iJet   = iStat + iModificateur + (rand() % 6);
    iSeuil = 7 + pEvt->iDifficulte + pDiff->iBonusSeuil;

    if (iJet >= iSeuil) {
        return RESULTAT_SUCCES;
    }
    if (iJet >= iSeuil - 3) {
        return RESULTAT_PARTIEL;
    }
    return RESULTAT_ECHEC;
}

/* ===== Application des effets sur le peloton de 43 ===== */

void fAppliquerEffets(EtatCourse *pEtat,
                      int iIdxCoureur,
                      int iIdxSoutien,
                      int iResultat,
                      const Evenement *pEvt,
                      ApprocheTactique approche)
{
    Coureur *pCoureur;
    int      iGain;
    int      iMalus;
    int      iUsureAjout = 5;
    char     sBuf[128];

    if (pEtat == NULL || pEvt == NULL) return;
    if (iIdxCoureur < 0 || iIdxCoureur >= NB_COUREURS) return;

    pCoureur = &pEtat->coureurs[iIdxCoureur];

    /* Gestion de la maintenance aux stands (remet mental et pneus/carbu) */
    if (iResultat != RESULTAT_ECHEC) {
        if (pEvt->type == EVT_PIT_STOP_PNEU || pEvt->type == EVT_DRAPEAU_ROUGE) {
            pCoureur->iUsure = 0;
            pCoureur->etatMental = MENTAL_OK;
        } else if (pEvt->type == EVT_PIT_STOP_CARBU) {
            pCoureur->iCarburant = CARBU_MAX;
            pCoureur->etatMental = MENTAL_OK;
        } else if (pEvt->type == EVT_MECANIQUE) {
            pCoureur->etatMental = MENTAL_OK;
        }
    }

    switch (iResultat) {
        case RESULTAT_SUCCES:
            iGain = pEvt->iBonusPlaces;
            if (approche == APPROCHE_PRUDENT) {
                iGain = (iGain > 1) ? iGain / 2 : 1;
            } else if (approche == APPROCHE_AGRESSIF) {
                iGain += 3;
            }

            fDeplacerDansPeloton(pEtat->coureurs, pEtat->adversaires,
                                 iIdxCoureur, -iGain);
            if (iIdxSoutien >= 0 && iIdxSoutien < NB_COUREURS) {
                fDeplacerDansPeloton(pEtat->coureurs, pEtat->adversaires,
                                     iIdxSoutien, -2);
            }

            iUsureAjout = (approche == APPROCHE_AGRESSIF) ? 12 : 4;
            if (pCoureur->iNumero == 95 && approche == APPROCHE_AGRESSIF) {
                iUsureAjout *= 2; /* Defaut de Flash McQueen */
            }
            pCoureur->iUsure += iUsureAjout;
            pEtat->iScoreEquipe += (approche == APPROCHE_AGRESSIF) ? 15 : 10;

            sprintf(sBuf, "SUCCES : %s remonte en P%d !",
                    pCoureur->sNom, pCoureur->iPosition);
            fLog(LOG_NIVEAU_RESULTAT, sBuf);
            break;

        case RESULTAT_PARTIEL:
            iUsureAjout = (approche == APPROCHE_AGRESSIF) ? 15 : 8;
            pCoureur->iUsure += iUsureAjout;
            pEtat->iScoreEquipe += 3;

            sprintf(sBuf, "PARTIEL : %s reste en P%d.",
                    pCoureur->sNom, pCoureur->iPosition);
            fLog(LOG_NIVEAU_RESULTAT, sBuf);
            break;

        case RESULTAT_ECHEC:
            iMalus = (int)(pEvt->iMalusPlaces * pEtat->difficulte.fMultiEffet);
            if (approche == APPROCHE_AGRESSIF) iMalus += 3;
            if (iMalus < 1) iMalus = 1;

            fDeplacerDansPeloton(pEtat->coureurs, pEtat->adversaires,
                                 iIdxCoureur, iMalus);

            /* Etat mental degrade (inspiration Dispatch) */
            if (pEvt->type == EVT_ACCROCHAGE || pEvt->type == EVT_DRAPEAU_ROUGE) {
                pCoureur->etatMental = MENTAL_PRESSION;
            } else if (pEvt->type == EVT_MECANIQUE || approche == APPROCHE_AGRESSIF) {
                pCoureur->etatMental = MENTAL_SURCHAUFFE;
            }

            pCoureur->iUsure     += 18;
            pCoureur->iCarburant -= 12;
            if (pCoureur->iCarburant < 0) pCoureur->iCarburant = 0;

            if (pCoureur->iUsure >= USURE_MAX || pCoureur->iCarburant <= 0) {
                pCoureur->bAbandonne  = 1;
                pCoureur->bDisponible = 0;
                pEtat->iAbandonsCourse++;
                fDeplacerDansPeloton(pEtat->coureurs, pEtat->adversaires,
                                     iIdxCoureur, NB_TOTAL_PILOTES);
                sprintf(sBuf, "ABANDON : %s est hors course !", pCoureur->sNom);
                fLog(LOG_NIVEAU_ERREUR, sBuf);
            } else {
                sprintf(sBuf, "ECHEC : %s chute en P%d (%s).",
                        pCoureur->sNom, pCoureur->iPosition,
                        fNomEtatMental(pCoureur->etatMental));
                fLog(LOG_NIVEAU_RESULTAT, sBuf);
            }
            break;

        default:
            break;
    }

    if (pCoureur->iUsure > USURE_MAX) pCoureur->iUsure = USURE_MAX;
    pCoureur->iCarburant -= 4;
    if (pCoureur->iCarburant < 0) pCoureur->iCarburant = 0;
}

void fPenaliserEvenementIgnore(EtatCourse *pEtat, const Evenement *pEvt)
{
    int iLeader;
    if (pEtat == NULL || pEvt == NULL) return;

    iLeader = fGetLeader(pEtat->coureurs);
    if (iLeader != -1) {
        fDeplacerDansPeloton(pEtat->coureurs, pEtat->adversaires, iLeader, 4);
        pEtat->coureurs[iLeader].iUsure += 10;
    }
    pEtat->iScoreEquipe -= 5;
    fLog(LOG_NIVEAU_ERREUR, "Appel ignore : penalite d'equipe (-4 places, -5 pts).");
}

/* ===== Affectation d'un coureur ===== */

int fAffecterCoureur(EtatCourse *pEtat,
                     int iIdxCoureur,
                     int iIdxSoutien,
                     ApprocheTactique approche)
{
    Evenement *pEvt;
    Coureur   *pSoutien = NULL;
    int        iResultat;
    int        iDuree;
    char       sBuf[128];

    if (pEtat == NULL) return -1;
    if (iIdxCoureur < 0 || iIdxCoureur >= NB_COUREURS) return -1;
    if (!pEtat->coureurs[iIdxCoureur].bDisponible ||
        pEtat->coureurs[iIdxCoureur].bAbandonne) {
        return -1;
    }

    if (iIdxSoutien >= 0 && iIdxSoutien < NB_COUREURS &&
        iIdxSoutien != iIdxCoureur &&
        pEtat->coureurs[iIdxSoutien].bDisponible &&
        !pEtat->coureurs[iIdxSoutien].bAbandonne) {
        pSoutien = &pEtat->coureurs[iIdxSoutien];
    }

    if (pEtat->iIdxEvtActuel >= pEtat->pListeEvts->iNb) return -1;
    pEvt = &pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel];

    iResultat = fCalculerResultat(&pEtat->coureurs[iIdxCoureur],
                                  pSoutien,
                                  pEvt,
                                  &pEtat->difficulte,
                                  approche);

    sprintf(sBuf, "Affectation : %s (%s) -> %s",
            pEtat->coureurs[iIdxCoureur].sNom,
            fNomApproche(approche),
            fNomTypeEvenement(pEvt->type));
    fLog(LOG_NIVEAU_ACTION, sBuf);

    fAppliquerEffets(pEtat, iIdxCoureur,
                     (pSoutien != NULL) ? iIdxSoutien : -1,
                     iResultat, pEvt, approche);

    /* Immobilisation temporaire du coureur principal */
    iDuree = pEvt->iDureeMission;
    if (iDuree > 0 && !pEtat->coureurs[iIdxCoureur].bAbandonne) {
        pEtat->coureurs[iIdxCoureur].bDisponible           = 0;
        pEtat->coureurs[iIdxCoureur].iToursMissionRestants = iDuree;
        fCopyString(pEtat->coureurs[iIdxCoureur].sMission,
                    fNomTypeEvenement(pEvt->type));

        if (pEvt->type == EVT_PIT_STOP_PNEU ||
            pEvt->type == EVT_PIT_STOP_CARBU) {
            fEnfileCoureur(&pEtat->filePit, iIdxCoureur, iDuree);
        }
    }

    /* Le soutien est aussi immobilise 1 tour */
    if (pSoutien != NULL && !pSoutien->bAbandonne) {
        pSoutien->bDisponible           = 0;
        pSoutien->iToursMissionRestants = 1;
        fCopyString(pSoutien->sMission, "Soutien Duo");
    }

    pEvt->bResolu = 1;
    return iResultat;
}

/* ===== Avancer au tour suivant ===== */

void fAvancerTour(EtatCourse *pEtat)
{
    char sBuf[64];
    int  i;

    if (pEtat == NULL) return;

    fMettreAJourDisponibilites(pEtat->coureurs);

    while (!fFileVide(&pEtat->filePit)) {
        int iIdx = pEtat->filePit.pTete->iIndexCoureur;
        if (pEtat->coureurs[iIdx].bDisponible) {
            fDefileCoureur(&pEtat->filePit);
        } else {
            break;
        }
    }

    /* Faire evoluer le peloton des 43 voitures */
    fSimulerTourPeloton(pEtat->coureurs, pEtat->adversaires);

    /* Enregistrer classement dans la matrice 2D */
    fEnregistrerClassement(&pEtat->classement, pEtat->coureurs);

    pEtat->iTourActuel++;

    for (i = 0; i < NB_COUREURS; i++) {
        if (!pEtat->coureurs[i].bAbandonne) {
            pEtat->coureurs[i].iCarburant -= 3;
            if (pEtat->coureurs[i].iCarburant < 0)
                pEtat->coureurs[i].iCarburant = 0;
            pEtat->coureurs[i].iUsure += 3;
            if (pEtat->coureurs[i].iUsure > USURE_MAX)
                pEtat->coureurs[i].iUsure = USURE_MAX;
        }
    }

    sprintf(sBuf, "--- Fin du tour %d ---", pEtat->iTourActuel);
    fLog(LOG_NIVEAU_INFO, sBuf);
}

int fEstTerminee(const EtatCourse *pEtat)
{
    if (pEtat == NULL) return 1;
    if (pEtat->bCourseTerminee) return 1;
    if (pEtat->iTourActuel >= pEtat->difficulte.iNbTours) return 1;
    if (pEtat->iAbandonsCourse >= NB_COUREURS) return 1;
    return 0;
}

void fLibererCourse(EtatCourse *pEtat)
{
    if (pEtat == NULL) return;
    fLibererListeEvenements(pEtat->pListeEvts);
    fDetruireFilePit(&pEtat->filePit);
    free(pEtat);
}
