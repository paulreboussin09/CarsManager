/**
 * @file main.c
 * @brief Point d'entree de l'application Piston Cup - Stratege de Course.
 *
 * Modes disponibles :
 *  - Par defaut : interface graphique Win32 (gui.c)
 *  - --console  : mode console couleur ANSI (fputs/fgets uniquement)
 *  - --test     : suite de tests unitaires
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

#include "stringManager.h"
#include "fileManager.h"
#include "logger.h"
#include "difficulte.h"
#include "coureurs.h"
#include "evenements.h"
#include "pitStop.h"
#include "course.h"
#include "sauvegarde.h"
#include "ui.h"
#include "gui.h"

/* ===== Activation des couleurs ANSI sur Windows ===== */

static void fActiverCouleursConsole(void)
{
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD  dwMode = 0;
    if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &dwMode)) {
        SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

/* ===== Tests unitaires (--test) ===== */

static int fExecuterTestsUnitaires(void)
{
    char            *pDup;
    char            *pIns;
    char            *pSub;
    char            *pCat;
    FilePit          file;
    ListeEvenements *pListe;
    EtatCourse      *pEtat;
    EtatCourse      *pEtatCharge;

    fAfficherLigne("=== EXECUTION DES TESTS UNITAIRES ===");

    pDup = fDuplicateString("Ka-Chow");
    assert(pDup != NULL);
    assert(fCompareString(pDup, "Ka-Chow") == 0);
    free(pDup);
    assert(fDuplicateString(NULL) == NULL);

    pIns = fInsertString("Flash ", "McQueen", 0);
    assert(pIns != NULL);
    assert(fCompareString(pIns, "Flash McQueen") == 0);
    free(pIns);

    pIns = fInsertString(" #95", "Flash", 5);
    assert(pIns != NULL);
    assert(fCompareString(pIns, "Flash #95") == 0);
    free(pIns);

    pSub = fSubString("PistonCup", 0, 5);
    assert(pSub != NULL);
    assert(fCompareString(pSub, "Piston") == 0);
    free(pSub);
    assert(fSubString("Test", 3, 1) == NULL);

    pCat = fConcatenateString("Radiator ", "Springs");
    assert(pCat != NULL);
    assert(fCompareString(pCat, "Radiator Springs") == 0);
    free(pCat);

    fAfficherLigne("[OK] StringManager (4 fonctions dynamiques)");

    fInitFilePit(&file);
    assert(fFileVide(&file) == 1);
    assert(fEnfileCoureur(&file, 0, 2) == 1);
    assert(fEnfileCoureur(&file, 1, 1) == 1);
    assert(file.iTaille == 2);
    assert(fDefileCoureur(&file) == 0);
    assert(fDefileCoureur(&file) == 1);
    assert(fFileVide(&file) == 1);
    fDetruireFilePit(&file);
    fAfficherLigne("[OK] PitStop (liste chainee FIFO)");

    pListe = fCreerListeEvenements(2);
    assert(pListe != NULL);
    fGenererCourse(pListe, 12, FREQ_LEGEND);
    assert(pListe->iNb >= 12);
    assert(pListe->iCapacite >= pListe->iNb);
    fLibererListeEvenements(pListe);
    fAfficherLigne("[OK] Evenements (tableau dynamique malloc/realloc)");

    pEtat = fInitialiserCourse(DIFFICULTE_ROOKIE);
    assert(pEtat != NULL);
    assert(pEtat->difficulte.iNbTours == TOURS_ROOKIE);
    assert(pEtat->coureurs[0].iPosition == 5);
    fDeplacerDansPeloton(pEtat->coureurs, pEtat->adversaires, 0, -2);
    assert(pEtat->coureurs[0].iPosition == 3);
    assert(fSauvegarderPartie(pEtat, "data/test_save.bin") == 1);

    pEtatCharge = fInitialiserCourse(DIFFICULTE_PRO);
    assert(pEtatCharge != NULL);
    assert(fChargerPartie(pEtatCharge, "data/test_save.bin") == 1);
    assert(pEtatCharge->difficulte.iNbTours == TOURS_ROOKIE);
    assert(pEtatCharge->coureurs[0].iPosition == 3);

    fLibererCourse(pEtat);
    fLibererCourse(pEtatCharge);
    remove("data/test_save.bin");
    fAfficherLigne("[OK] Peloton 43 voitures, Course & Sauvegarde binaire");

    fAfficherLigne("=== TOUS LES TESTS ONT REUSSI ===");
    return 0;
}

/* ===== Mode Console (--console) ===== */

static int fLancerConsole(void)
{
    int bRejouer = 1;

    fActiverCouleursConsole();

    while (bRejouer) {
        EtatCourse       *pEtat = NULL;
        NiveauDifficulte  niveau;
        int               iChoixDiff;
        int               bContinuer = 1;

        fInitLogger();
        fLog(LOG_NIVEAU_INFO, "Demarrage mode console Piston Cup (43 voitures).");

        fAfficherBanniere();

        if (fFichierExiste(CHEMIN_SAVE_BIN)) {
            if (fDemanderConfirmation("Une sauvegarde existe. Charger la partie ? (o/n) : ")) {
                pEtat = fInitialiserCourse(DIFFICULTE_PRO);
                if (pEtat != NULL && fChargerPartie(pEtat, CHEMIN_SAVE_BIN)) {
                    fAfficherLigne(COL_VERT "Partie chargee avec succes !" COL_RESET);
                } else {
                    if (pEtat != NULL) fLibererCourse(pEtat);
                    pEtat = NULL;
                    fAfficherLigne(COL_JAUNE "Echec du chargement, nouvelle partie." COL_RESET);
                }
            }
        }

        if (pEtat == NULL) {
            fAfficherIntro();
            iChoixDiff = fAfficherMenuDifficulte();
            niveau     = (NiveauDifficulte)iChoixDiff;

            pEtat = fInitialiserCourse(niveau);
            if (pEtat == NULL) {
                fAfficherLigne("Erreur critique : allocation memoire impossible.");
                fFermerLogger();
                return 1;
            }

            fEcrireEnteteHistorique(pEtat);
        }

        while (bContinuer && !fEstTerminee(pEtat)) {
            int iTourCourant = pEtat->iTourActuel + 1;

            fLogTour(iTourCourant);

            while (bContinuer &&
                   pEtat->iIdxEvtActuel < pEtat->pListeEvts->iNb &&
                   pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel].iTour == iTourCourant) {

                Evenement       *pEvt = &pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel];
                int              iIdxCoureur;
                int              iIdxSoutien = -1;
                ApprocheTactique approche;
                int              iResultat;

                fAfficherEtatEquipe(pEtat);
                fAfficherEvenement(pEvt, iTourCourant, pEtat->difficulte.iNbTours);
                fAfficherCoureursDispo(pEtat, pEvt);

                iIdxCoureur = fDemanderChoixCoureur(pEtat);

                if (iIdxCoureur == -1) {
                    bContinuer = 0;
                    break;
                } else if (iIdxCoureur == -2) {
                    fPenaliserEvenementIgnore(pEtat, pEvt);
                } else {
                    if (pEvt->bAutoriseDuo) {
                        iIdxSoutien = fDemanderChoixSoutien(pEtat, iIdxCoureur);
                    }
                    approche  = fDemanderApproche();
                    iResultat = fAffecterCoureur(pEtat, iIdxCoureur, iIdxSoutien, approche);

                    fAfficherResultatAction(&pEtat->coureurs[iIdxCoureur], pEvt, iResultat);
                    fEcrireEvenementHistorique(pEvt,
                                               &pEtat->coureurs[iIdxCoureur],
                                               iResultat,
                                               iTourCourant);
                    fAttendreTouche();
                }

                pEtat->iIdxEvtActuel++;
            }

            if (bContinuer) {
                fAvancerTour(pEtat);
            }
        }

        if (bContinuer) {
            fAfficherClassementFinal(pEtat);
            fAfficherCinematiqueFinale(pEtat);
            fEcrireResultatFinal(pEtat);
            fSauvegarderPartie(pEtat, CHEMIN_SAVE_BIN);
            bRejouer = fGererFinPartie(pEtat);
        } else {
            bRejouer = 0;
        }

        fLibererCourse(pEtat);
        fFermerLogger();
    }

    return 0;
}

/* ===== Point d'entree ===== */

int main(int argc, char *argv[])
{
    if (argc > 1 && fCompareString(argv[1], "--test") == 0) {
        return fExecuterTestsUnitaires();
    }

    if (argc > 1 && fCompareString(argv[1], "--console") == 0) {
        return fLancerConsole();
    }

    return fLancerGUI();
}
