/**
 * @file sauvegarde.c
 * @brief Implementation du module de sauvegarde (binaire + texte).
 */

#include "sauvegarde.h"
#include "fileManager.h"
#include "logger.h"
#include "stringManager.h"
#include <stdio.h>
#include <stdlib.h>

#define MAGIC_NUMBER 0xC4A50002  /**< Version 2 : peloton de 43 voitures */

/* ===== Binaire ===== */

int fSauvegarderPartie(const EtatCourse *pEtat, const char *sChemin)
{
    FILE        *pFic;
    unsigned int iMagic = MAGIC_NUMBER;
    int          iVer   = 2;

    if (pEtat == NULL || sChemin == NULL) return 0;

    pFic = fOuvrirBinaireEcriture(sChemin);
    if (pFic == NULL) {
        fLog(LOG_NIVEAU_ERREUR, "Sauvegarde : impossible d'ouvrir le fichier binaire");
        return 0;
    }

    fwrite(&iMagic, sizeof(unsigned int), 1, pFic);
    fwrite(&iVer,   sizeof(int), 1, pFic);

    fwrite(pEtat->coureurs,         sizeof(Coureur) * NB_COUREURS, 1, pFic);
    fwrite(pEtat->adversaires,      sizeof(ConcurrentIA) * NB_ADVERSAIRES, 1, pFic);
    fwrite(&pEtat->classement,      sizeof(Classement), 1, pFic);
    fwrite(&pEtat->difficulte,      sizeof(Difficulte), 1, pFic);
    fwrite(&pEtat->iTourActuel,     sizeof(int), 1, pFic);
    fwrite(&pEtat->iIdxEvtActuel,   sizeof(int), 1, pFic);
    fwrite(&pEtat->iScoreEquipe,    sizeof(int), 1, pFic);
    fwrite(&pEtat->bCourseTerminee, sizeof(int), 1, pFic);
    fwrite(&pEtat->iAbandonsCourse, sizeof(int), 1, pFic);

    fFermerFichier(pFic);
    fLog(LOG_NIVEAU_INFO, "Sauvegarde binaire effectuee.");
    return 1;
}

int fChargerPartie(EtatCourse *pEtat, const char *sChemin)
{
    FILE        *pFic;
    unsigned int iMagic;
    int          iVer;

    if (pEtat == NULL || sChemin == NULL) return 0;

    pFic = fOuvrirBinaireLecture(sChemin);
    if (pFic == NULL) return 0;

    if (fread(&iMagic, sizeof(unsigned int), 1, pFic) != 1 ||
        fread(&iVer,   sizeof(int), 1, pFic) != 1) {
        fFermerFichier(pFic);
        return 0;
    }

    if (iMagic != MAGIC_NUMBER) {
        fLog(LOG_NIVEAU_ERREUR, "Sauvegarde : version incompatible ou fichier invalide");
        fFermerFichier(pFic);
        return 0;
    }

    fread(pEtat->coureurs,         sizeof(Coureur) * NB_COUREURS, 1, pFic);
    fread(pEtat->adversaires,      sizeof(ConcurrentIA) * NB_ADVERSAIRES, 1, pFic);
    fread(&pEtat->classement,      sizeof(Classement), 1, pFic);
    fread(&pEtat->difficulte,      sizeof(Difficulte), 1, pFic);
    fread(&pEtat->iTourActuel,     sizeof(int), 1, pFic);
    fread(&pEtat->iIdxEvtActuel,   sizeof(int), 1, pFic);
    fread(&pEtat->iScoreEquipe,    sizeof(int), 1, pFic);
    fread(&pEtat->bCourseTerminee, sizeof(int), 1, pFic);
    fread(&pEtat->iAbandonsCourse, sizeof(int), 1, pFic);

    fFermerFichier(pFic);
    fLog(LOG_NIVEAU_INFO, "Sauvegarde binaire chargee.");
    return 1;
}

/* ===== Texte ===== */

void fEcrireEnteteHistorique(const EtatCourse *pEtat)
{
    FILE *pFic;
    char  sBuf[128];
    int   i;

    if (pEtat == NULL) return;

    pFic = fOuvrirFichierEcriture(CHEMIN_HISTORIQUE);
    if (pFic == NULL) return;

    fputs("==============================================\n", pFic);
    fputs("   PISTON CUP (43 Voitures) - Historique\n", pFic);
    fputs("==============================================\n", pFic);

    fputs("Mode : ", pFic);
    fputs(pEtat->difficulte.sNom, pFic);
    fputs("\n", pFic);

    sprintf(sBuf, "Nb tours prevus : %d\n", pEtat->difficulte.iNbTours);
    fputs(sBuf, pFic);

    fputs("\nEcurie Radiator Springs Racing :\n", pFic);
    for (i = 0; i < NB_COUREURS; i++) {
        sprintf(sBuf, "  - %s #%d (Depart P%d/43)\n",
                pEtat->coureurs[i].sNom,
                pEtat->coureurs[i].iNumero,
                pEtat->coureurs[i].iPosition);
        fputs(sBuf, pFic);
    }
    fputs("\n--- Deroulement ---\n\n", pFic);

    fFermerFichier(pFic);
}

void fEcrireEvenementHistorique(const Evenement *pEvt,
                                const Coureur   *pCoureur,
                                int              iResultat,
                                int              iTour)
{
    FILE       *pFic;
    char        sBuf[256];
    const char *sRes;

    if (pEvt == NULL || pCoureur == NULL) return;

    pFic = fOuvrirFichierAjout(CHEMIN_HISTORIQUE);
    if (pFic == NULL) return;

    sprintf(sBuf, "Tour %d : %s\n", iTour, fNomTypeEvenement(pEvt->type));
    fputs(sBuf, pFic);

    sprintf(sBuf, "  Coureur : %s (P%d/43)\n", pCoureur->sNom, pCoureur->iPosition);
    fputs(sBuf, pFic);

    switch (iResultat) {
        case RESULTAT_SUCCES:  sRes = "SUCCES";  break;
        case RESULTAT_PARTIEL: sRes = "PARTIEL"; break;
        default:               sRes = "ECHEC";   break;
    }

    fputs("  Resultat : ", pFic);
    fputs(sRes, pFic);
    fputs("\n\n", pFic);

    fFermerFichier(pFic);
}

void fEcrireResultatFinal(const EtatCourse *pEtat)
{
    FILE *pFic;
    char  sBuf[128];
    int   iPos;
    int   j;

    if (pEtat == NULL) return;

    pFic = fOuvrirFichierAjout(CHEMIN_HISTORIQUE);
    if (pFic == NULL) return;

    fputs("\n==============================================\n", pFic);
    fputs("        CLASSEMENT FINAL (TOP 10 + ECURIE)\n", pFic);
    fputs("==============================================\n", pFic);

    for (iPos = 1; iPos <= NB_TOTAL_PILOTES; iPos++) {
        for (j = 0; j < NB_COUREURS; j++) {
            if (pEtat->coureurs[j].iPosition == iPos) {
                sprintf(sBuf, "  P%02d - [EQUIPE] %s (#%02d)%s\n",
                        iPos, pEtat->coureurs[j].sNom, pEtat->coureurs[j].iNumero,
                        pEtat->coureurs[j].bAbandonne ? " [ABANDON]" : "");
                fputs(sBuf, pFic);
            }
        }
        if (iPos <= 10) {
            for (j = 0; j < NB_ADVERSAIRES; j++) {
                if (pEtat->adversaires[j].iPosition == iPos) {
                    sprintf(sBuf, "  P%02d - %s (#%02d)\n",
                            iPos, pEtat->adversaires[j].sNom,
                            pEtat->adversaires[j].iNumero);
                    fputs(sBuf, pFic);
                }
            }
        }
    }

    sprintf(sBuf, "\nScore equipe : %d points\n", pEtat->iScoreEquipe);
    fputs(sBuf, pFic);
    fputs("==============================================\n", pFic);

    fFermerFichier(pFic);
}
