/**
 * @file ui.c
 * @brief Implementation de l'interface utilisateur (fputs / fgets + ANSI).
 *
 * Respecte strictement la consigne : aucun appel a printf ou scanf.
 */

#include "ui.h"
#include "sauvegarde.h"
#include "stringManager.h"
#include "logger.h"
#include <stdio.h>   /* fputs, fgets, sprintf, stdout, stdin */
#include <stdlib.h>  /* atoi */

/* ===== Helper interne de saisie securisee ===== */

static int fLireSaisie(char *sBuf, int iTaille)
{
    int iLen;

    if (sBuf == NULL || iTaille <= 0) return 0;

    if (fgets(sBuf, iTaille, stdin) == NULL) {
        sBuf[0] = '\0';
        return 0;
    }

    iLen = fGetLength(sBuf);
    if (iLen > 0 && sBuf[iLen - 1] == '\n') {
        sBuf[iLen - 1] = '\0';
    } else {
        fNettoyerBuffer();
    }

    return 1;
}

static const char *fCouleurJauge(int iPct)
{
    if (iPct >= 60) return COL_VERT;
    if (iPct >= 30) return COL_JAUNE;
    return COL_ROUGE_VIF;
}

/* ===== Helpers d'affichage (fputs uniquement) ===== */

void fAfficherLigne(const char *sTexte)
{
    if (sTexte != NULL) {
        fputs(sTexte, stdout);
    }
    fputs("\n", stdout);
}

void fAfficherInt(int iValeur)
{
    char sBuf[32];
    sprintf(sBuf, "%d", iValeur);
    fputs(sBuf, stdout);
}

void fAfficherBordure(char cCarac, const char *sCouleur)
{
    char sLigne[LARGEUR_MENU + 2];
    int  i;

    for (i = 0; i < LARGEUR_MENU; i++) {
        sLigne[i] = cCarac;
    }
    sLigne[LARGEUR_MENU]     = '\n';
    sLigne[LARGEUR_MENU + 1] = '\0';

    if (sCouleur != NULL) fputs(sCouleur, stdout);
    fputs(sLigne, stdout);
    if (sCouleur != NULL) fputs(COL_RESET, stdout);
}

void fNettoyerBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

void fAttendreTouche(void)
{
    char sBuf[TAILLE_SAISIE];
    fputs(COL_GRIS "\n[Appuyez sur Entree pour continuer...] " COL_RESET, stdout);
    fflush(stdout);
    fLireSaisie(sBuf, TAILLE_SAISIE);
}

/* ===== Ecrans principaux ===== */

void fAfficherBanniere(void)
{
    fputs("\n", stdout);
    fAfficherBordure('=', COL_ROUGE_VIF);
    fputs(COL_OR COL_GRAS, stdout);
    fAfficherLigne("            PISTON CUP - STRATEGE DE COURSE (43 VOITURES)");
    fputs(COL_ROUGE_VIF, stdout);
    fAfficherLigne("               Ecurie Radiator Springs Racing (#95)");
    fputs(COL_RESET, stdout);
    fAfficherBordure('=', COL_ROUGE_VIF);
    fputs(COL_JAUNE, stdout);
    fAfficherLigne("      \"Braquer a droite pour tourner a gauche !\" -- Doc Hudson");
    fputs(COL_RESET, stdout);
    fAfficherBordure('=', COL_ROUGE_VIF);
    fputs("\n", stdout);
}

void fAfficherIntro(void)
{
    fAfficherLigne(COL_GRAS "Bienvenue au Florida International Speedway !" COL_RESET);
    fAfficherLigne("Reglement multi-voitures de la Piston Cup : l'ecurie Radiator");
    fAfficherLigne("Springs aligne 4 bolides (#95, #44, #27, #51) face a 39 rivaux");
    fAfficherLigne("redoutables (The King #43, Chick Hicks #86, Jackson Storm #20...).");
    fputs("\n", stdout);
    fAfficherLigne(COL_CYAN "Votre role (Doc Hudson, Crew Chief) :" COL_RESET);
    fAfficherLigne(" - Affectez le bon pilote a chaque appel radio (solo ou duo).");
    fAfficherLigne(" - Choisissez l'approche tactique (Prudent / Equilibre / Agressif).");
    fAfficherLigne(" - Surveillez les defauts, le moral et les arrets aux stands !");
    fAfficherLigne(COL_GRIS " (Tapez 'M' ou '0' a tout moment pour ouvrir le menu)" COL_RESET);
    fAttendreTouche();
}

int fAfficherMenuDifficulte(void)
{
    char sBuf[TAILLE_SAISIE];
    int  iChoix = -1;

    while (iChoix < 1 || iChoix > 3) {
        fAfficherBordure('-', COL_CYAN);
        fAfficherLigne(COL_GRAS "             CHOIX DU NIVEAU DE DIFFICULTE" COL_RESET);
        fAfficherBordure('-', COL_CYAN);
        fAfficherLigne("  " COL_VERT "[1] ROOKIE" COL_RESET " :  5 tours | Depart P5-P15  | Malus x0.7");
        fAfficherLigne("  " COL_JAUNE "[2] PRO   " COL_RESET " : 10 tours | Depart P12-P28 | Regles standard");
        fAfficherLigne("  " COL_ROUGE_VIF "[3] LEGEND" COL_RESET " : 12 tours | Depart P25-P41 | Malus x1.5 & crises");
        fAfficherBordure('-', COL_CYAN);
        fputs("Votre choix (1-3) : ", stdout);
        fflush(stdout);

        if (!fLireSaisie(sBuf, TAILLE_SAISIE)) {
            return DIFFICULTE_PRO;
        }

        iChoix = atoi(sBuf);
        if (iChoix < 1 || iChoix > 3) {
            fAfficherLigne(COL_ROUGE "Choix invalide. Veuillez entrer 1, 2 ou 3." COL_RESET);
        }
    }

    return iChoix - 1;
}

void fAfficherEtatEquipe(const EtatCourse *pEtat)
{
    char sBuf[256];
    int  i;

    if (pEtat == NULL) return;

    fputs("\n", stdout);
    fAfficherBordure('=', COL_CYAN);
    sprintf(sBuf, "  PISTON CUP [%s] - TOUR %d / %d  |  Score : %d pts  |  43 Voitures",
            pEtat->difficulte.sNom,
            pEtat->iTourActuel + 1,
            pEtat->difficulte.iNbTours,
            pEtat->iScoreEquipe);
    fputs(COL_GRAS, stdout);
    fAfficherLigne(sBuf);
    fputs(COL_RESET, stdout);
    fAfficherBordure('-', COL_CYAN);

    for (i = 0; i < NB_COUREURS; i++) {
        const Coureur *c = &pEtat->coureurs[i];
        int iPneus = 100 - c->iUsure;

        if (c->bAbandonne) {
            sprintf(sBuf, "  " COL_ROUGE "P%02d/43 | %-19s #%02d | [ABANDONNE]" COL_RESET,
                    c->iPosition, c->sNom, c->iNumero);
            fAfficherLigne(sBuf);
        } else {
            const char *sColEtat = c->bDisponible ? COL_VERT : COL_JAUNE;
            const char *sTagEtat = c->bDisponible ? "DISPO" : "MISSION";
            const char *sColMental = (c->etatMental == MENTAL_OK) ? COL_GRIS : COL_ROUGE_VIF;

            sprintf(sBuf, "  " COL_GRAS "P%02d/43" COL_RESET " | %-19s #%02d | %s[%s]" COL_RESET,
                    c->iPosition, c->sNom, c->iNumero, sColEtat, sTagEtat);
            fputs(sBuf, stdout);

            if (!c->bDisponible) {
                sprintf(sBuf, " (%dt)", c->iToursMissionRestants);
                fputs(sBuf, stdout);
            }

            sprintf(sBuf, " | Pneus:%s%3d%%" COL_RESET " Carb:%s%3d%%" COL_RESET " | %s%s" COL_RESET,
                    fCouleurJauge(iPneus), iPneus,
                    fCouleurJauge(c->iCarburant), c->iCarburant,
                    sColMental, fNomEtatMental(c->etatMental));
            fAfficherLigne(sBuf);
        }
    }
    fAfficherBordure('=', COL_CYAN);
}

void fAfficherEvenement(const Evenement *pEvt, int iTour, int iNbTours)
{
    char        sBuf[160];
    const char *sColTitre;
    int         i;

    if (pEvt == NULL) return;

    sColTitre = (pEvt->type == EVT_DRAPEAU_ROUGE || pEvt->type == EVT_ACCROCHAGE ||
                 pEvt->type == EVT_MECANIQUE) ? COL_ROUGE_VIF : COL_OR;

    fputs("\n", stdout);
    fAfficherBordure('*', sColTitre);
    sprintf(sBuf, "  %s TOUR %d/%d : %s",
            pEvt->bEstSecondaire ? "[APPEL URGENT #2]" : "[APPEL RADIO]",
            iTour, iNbTours, fNomTypeEvenement(pEvt->type));
    fputs(sColTitre, stdout);
    fputs(COL_GRAS, stdout);
    fAfficherLigne(sBuf);
    fputs(COL_RESET, stdout);
    fAfficherBordure('-', sColTitre);

    fputs("  ", stdout);
    fAfficherLigne(pEvt->sDescription);
    fputs("\n", stdout);

    sprintf(sBuf, "  Stat cle : " COL_CYAN "%-10s" COL_RESET " | Difficulte : " COL_JAUNE,
            pEvt->sStatCle);
    fputs(sBuf, stdout);
    for (i = 0; i < 5; i++) {
        fputs((i < pEvt->iDifficulte) ? "*" : "-", stdout);
    }
    fputs(COL_RESET, stdout);

    if (pEvt->iDureeMission > 0) {
        sprintf(sBuf, " | Immobilisation : %d tr(s)", pEvt->iDureeMission);
        fputs(sBuf, stdout);
    }
    if (pEvt->bAutoriseDuo) {
        fputs(COL_MAGENTA " | [DUO POSSIBLE]" COL_RESET, stdout);
    }
    fputs("\n", stdout);
    fAfficherBordure('*', sColTitre);
}

void fAfficherCoureursDispo(const EtatCourse *pEtat, const Evenement *pEvt)
{
    char sBuf[256];
    int  i;
    int  iNbDispo = 0;

    if (pEtat == NULL || pEvt == NULL) return;

    fAfficherLigne("\nAffectation des pilotes (Team Radiator Springs) :");
    for (i = 0; i < NB_COUREURS; i++) {
        const Coureur *c = &pEtat->coureurs[i];
        int iStat = fGetStatCle(c, pEvt->sStatCle);

        if (c->bAbandonne) {
            sprintf(sBuf, "  " COL_GRIS "[%d] %-19s #%02d  -- HORS COURSE --" COL_RESET,
                    i + 1, c->sNom, c->iNumero);
        } else if (!c->bDisponible) {
            sprintf(sBuf, "  " COL_JAUNE "[%d] %-19s #%02d  -- INDISPONIBLE (%s, %d trs) --" COL_RESET,
                    i + 1, c->sNom, c->iNumero,
                    c->sMission, c->iToursMissionRestants);
        } else {
            sprintf(sBuf, "  " COL_VERT "[%d]" COL_RESET " %-19s #%02d (P%02d) | %s:%2d/10 | Pneus:%s%3d%%" COL_RESET " | Carb:%s%3d%%" COL_RESET,
                    i + 1, c->sNom, c->iNumero, c->iPosition,
                    pEvt->sStatCle, iStat,
                    fCouleurJauge(100 - c->iUsure), 100 - c->iUsure,
                    fCouleurJauge(c->iCarburant), c->iCarburant);
            iNbDispo++;
        }
        fAfficherLigne(sBuf);
    }

    if (iNbDispo == 0) {
        fAfficherLigne(COL_ROUGE_VIF "  [!] Aucun coureur disponible ce tour !" COL_RESET);
    }
    fAfficherLigne(COL_GRIS "  [M] Menu Doc Hudson (Stats / Classement 43 / Pause / Quitter)" COL_RESET);
}

void fAfficherResultatAction(const Coureur *pCoureur,
                              const Evenement *pEvt,
                              int iResultat)
{
    char sBuf[180];

    if (pCoureur == NULL || pEvt == NULL) return;

    fputs("\n", stdout);
    if (iResultat == RESULTAT_SUCCES) {
        fAfficherBordure('-', COL_VERT);
        sprintf(sBuf, "  [SUCCES !] %s gere '%s' -> Desormais P%02d/43 !",
                pCoureur->sNom, fNomTypeEvenement(pEvt->type), pCoureur->iPosition);
        fputs(COL_VERT COL_GRAS, stdout);
        fAfficherLigne(sBuf);
        fputs(COL_RESET, stdout);
        fAfficherBordure('-', COL_VERT);
    } else if (iResultat == RESULTAT_PARTIEL) {
        fAfficherBordure('-', COL_JAUNE);
        sprintf(sBuf, "  [PARTIEL] %s limite la casse (P%02d/43). (+3 pts)",
                pCoureur->sNom, pCoureur->iPosition);
        fputs(COL_JAUNE, stdout);
        fAfficherLigne(sBuf);
        fputs(COL_RESET, stdout);
        fAfficherBordure('-', COL_JAUNE);
    } else {
        fAfficherBordure('-', COL_ROUGE_VIF);
        sprintf(sBuf, "  [ECHEC !] %s est en difficulte sur '%s' !",
                pCoureur->sNom, fNomTypeEvenement(pEvt->type));
        fputs(COL_ROUGE_VIF COL_GRAS, stdout);
        fAfficherLigne(sBuf);
        fputs(COL_RESET, stdout);
        if (pCoureur->bAbandonne) {
            fAfficherLigne(COL_ROUGE "  -> CATASTROPHE : Abandon definitif de la voiture !" COL_RESET);
        } else {
            sprintf(sBuf, "  -> Chute en P%02d/43 | Etat : %s",
                    pCoureur->iPosition, fNomEtatMental(pCoureur->etatMental));
            fAfficherLigne(sBuf);
        }
        fAfficherBordure('-', COL_ROUGE_VIF);
    }
}

void fAfficherClassementFinal(const EtatCourse *pEtat)
{
    char sBuf[160];
    int  iPos;
    int  j;

    if (pEtat == NULL) return;

    fputs("\n", stdout);
    fAfficherBordure('=', COL_OR);
    fAfficherLigne(COL_OR COL_GRAS "        CLASSEMENT FINAL - PISTON CUP (TOP 10 + ECURIE)" COL_RESET);
    fAfficherBordure('=', COL_OR);

    for (iPos = 1; iPos <= NB_TOTAL_PILOTES; iPos++) {
        for (j = 0; j < NB_COUREURS; j++) {
            const Coureur *c = &pEtat->coureurs[j];
            if (c->iPosition == iPos) {
                sprintf(sBuf, "  " COL_VERT COL_GRAS "P%02d - [RADIATOR] %-19s (#%02d)%s" COL_RESET,
                        iPos, c->sNom, c->iNumero,
                        c->bAbandonne ? " [ABANDON]" : "");
                fAfficherLigne(sBuf);
            }
        }
        if (iPos <= 10) {
            for (j = 0; j < NB_ADVERSAIRES; j++) {
                const ConcurrentIA *a = &pEtat->adversaires[j];
                if (a->iPosition == iPos) {
                    sprintf(sBuf, "  P%02d - %-29s (#%02d)",
                            iPos, a->sNom, a->iNumero);
                    fAfficherLigne(sBuf);
                }
            }
        }
    }

    fAfficherBordure('-', COL_OR);
    sprintf(sBuf, "  Score total de l'ecurie : %d points", pEtat->iScoreEquipe);
    fAfficherLigne(sBuf);
    fAfficherBordure('=', COL_OR);
}

void fAfficherCinematiqueFinale(const EtatCourse *pEtat)
{
    int iLeader;
    int iMeilleurePos = NB_TOTAL_PILOTES;

    if (pEtat == NULL) return;

    iLeader = fGetLeader(pEtat->coureurs);
    if (iLeader != -1) {
        iMeilleurePos = pEtat->coureurs[iLeader].iPosition;
    }

    fputs("\n", stdout);
    if (pEtat->iAbandonsCourse >= NB_COUREURS) {
        fAfficherBordure('#', COL_ROUGE_VIF);
        fAfficherLigne(COL_ROUGE_VIF COL_GRAS "                    DEFAITE - ABANDON TOTAL" COL_RESET);
        fAfficherBordure('#', COL_ROUGE_VIF);
        fAfficherLigne(COL_ROUGE "Tous vos bolides ont abandonne... Doc Hudson baisse le chapeau." COL_RESET);
    } else if (iMeilleurePos == 1) {
        fAfficherBordure('*', COL_OR);
        fAfficherLigne(COL_OR COL_GRAS "              VICTOIRE !! CHAMPION DE LA PISTON CUP !" COL_RESET);
        fAfficherBordure('*', COL_OR);
        fAfficherLigne(COL_OR COL_GRAS "KA-CHOW !! Vous terminez P1 sur 43 !" COL_RESET);
        fAfficherLigne("Doc Hudson sourit depuis le muret des stands : vous avez mene");
        fAfficherLigne("l'ecurie Radiator Springs au sommet devant les 43 voitures !");
    } else if (iMeilleurePos <= 3) {
        fAfficherBordure('*', COL_VERT);
        fAfficherLigne(COL_VERT COL_GRAS "              VICTOIRE SUR LE PODIUM (TOP 3 / 43) !" COL_RESET);
        fAfficherBordure('*', COL_VERT);
        fAfficherLigne("Superbe demonstration tactique de Doc Hudson ! L'ecurie monte");
        fAfficherLigne("sur le podium de la Piston Cup !");
    } else {
        fAfficherBordure('#', COL_ROUGE);
        fAfficherLigne(COL_ROUGE COL_GRAS "                   DEFAITE - HORS DU PODIUM" COL_RESET);
        fAfficherBordure('#', COL_ROUGE);
        fAfficherLigne(COL_JAUNE "Course rude dans le peloton des 43 voitures (aucun pilote sur le podium)." COL_RESET);
        fAfficherLigne("Doc Hudson : \"L'important, c'est d'apprendre de chaque virage.\"");
    }
    fputs("\n", stdout);
}

/* ===== Menu in-game ===== */

void fAfficherStatsCoureurs(const EtatCourse *pEtat)
{
    char sBuf[200];
    int  i;

    if (pEtat == NULL) return;

    fputs("\n", stdout);
    fAfficherBordure('=', COL_CYAN);
    fAfficherLigne(COL_GRAS "          STATISTIQUES & DEFAUTS DES PILOTES" COL_RESET);
    fAfficherBordure('-', COL_CYAN);
    fAfficherLigne("  Nom                 #  | VIT END TEC MEN | Pneus Carb | Mental");
    fAfficherBordure('-', COL_CYAN);

    for (i = 0; i < NB_COUREURS; i++) {
        const Coureur *c = &pEtat->coureurs[i];
        sprintf(sBuf, "  %-19s %02d |  %2d  %2d  %2d  %2d | %3d%%  %3d%% | %s",
                c->sNom, c->iNumero,
                c->stats.iVitesse, c->stats.iEndurance,
                c->stats.iTechnique, c->stats.iMental,
                100 - c->iUsure, c->iCarburant,
                c->bAbandonne ? "ABANDON" : fNomEtatMental(c->etatMental));
        fAfficherLigne(sBuf);
        sprintf(sBuf, "    " COL_GRIS "Trait : %s" COL_RESET, c->sDefaut);
        fAfficherLigne(sBuf);
    }
    fAfficherBordure('-', COL_CYAN);
    fAfficherLigne(COL_MAGENTA "  Affinites Duo (sur Drapeau Rouge / Strategie) :" COL_RESET);
    fAfficherLigne("   - " COL_VERT "Flash McQueen (#95) + Cruz Ramirez (#51)" COL_RESET "        : Synergie (+3)");
    fAfficherLigne("   - " COL_ROUGE_VIF "Flash McQueen (#95) + Francesco Bernoulli (#27)" COL_RESET " : Clash d'ego (-2)");
    fAfficherLigne("   - " COL_CYAN "Autres combinaisons" COL_RESET "                            : Soutien (+1)");
    fAfficherBordure('=', COL_CYAN);
}

void fAfficherEvenementsActifs(const EtatCourse *pEtat)
{
    char sBuf[160];
    int  i;
    int  iActifs = 0;

    if (pEtat == NULL) return;

    fputs("\n", stdout);
    fAfficherBordure('-', COL_CYAN);
    fAfficherLigne("       EVENEMENT ACTUEL & MISSIONS EN COURS");
    fAfficherBordure('-', COL_CYAN);

    if (pEtat->iIdxEvtActuel < pEtat->pListeEvts->iNb) {
        const Evenement *pEvt = &pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel];
        sprintf(sBuf, "  Tour %d/%d : %s (Stat: %s, Diff: %d/5)",
                pEtat->iTourActuel + 1, pEtat->difficulte.iNbTours,
                fNomTypeEvenement(pEvt->type), pEvt->sStatCle, pEvt->iDifficulte);
        fAfficherLigne(sBuf);
    }

    fAfficherLigne("\n  Coureurs immobilises :");
    for (i = 0; i < NB_COUREURS; i++) {
        const Coureur *c = &pEtat->coureurs[i];
        if (!c->bDisponible && !c->bAbandonne) {
            sprintf(sBuf, "   - %s (#%02d) : %s (%d tour(s) restant(s))",
                    c->sNom, c->iNumero, c->sMission, c->iToursMissionRestants);
            fAfficherLigne(sBuf);
            iActifs++;
        }
    }
    if (iActifs == 0) {
        fAfficherLigne("   Aucun coureur immobilise.");
    }

    sprintf(sBuf, "\n  File pit stop en attente : %d voiture(s)",
            pEtat->filePit.iTaille);
    fAfficherLigne(sBuf);
    fAfficherBordure('-', COL_CYAN);
}

void fAfficherPelotonComplet(const EtatCourse *pEtat)
{
    char sBuf[128];
    int  iPos;
    int  j;

    if (pEtat == NULL) return;

    fputs("\n", stdout);
    fAfficherBordure('=', COL_OR);
    fAfficherLigne(COL_GRAS "           CLASSEMENT LIVE DES 43 VOITURES" COL_RESET);
    fAfficherBordure('-', COL_OR);

    for (iPos = 1; iPos <= NB_TOTAL_PILOTES; iPos++) {
        for (j = 0; j < NB_COUREURS; j++) {
            if (pEtat->coureurs[j].iPosition == iPos) {
                sprintf(sBuf, "  " COL_VERT COL_GRAS "P%02d | [EQUIPE] %-22s #%02d" COL_RESET,
                        iPos, pEtat->coureurs[j].sNom, pEtat->coureurs[j].iNumero);
                fAfficherLigne(sBuf);
            }
        }
        for (j = 0; j < NB_ADVERSAIRES; j++) {
            if (pEtat->adversaires[j].iPosition == iPos) {
                sprintf(sBuf, "  P%02d | %-31s #%02d",
                        iPos, pEtat->adversaires[j].sNom, pEtat->adversaires[j].iNumero);
                fAfficherLigne(sBuf);
            }
        }
    }
    fAfficherBordure('=', COL_OR);
}

int fGererMenuInGame(EtatCourse *pEtat)
{
    char sBuf[TAILLE_SAISIE];
    int  iChoix = 0;

    while (1) {
        fputs("\n", stdout);
        fAfficherBordure('=', COL_CYAN);
        fAfficherLigne(COL_GRAS "             MENU DOC HUDSON (EN COURSE)" COL_RESET);
        fAfficherBordure('-', COL_CYAN);
        fAfficherLigne("  [1] Reprendre la course");
        fAfficherLigne("  [2] Stats detaillees & defauts des coureurs");
        fAfficherLigne("  [3] Evenement actuel et missions en cours");
        fAfficherLigne("  [4] Classement complet des 43 voitures");
        fAfficherLigne("  [5] Pause");
        fAfficherLigne("  [6] Sauvegarder et quitter la course");
        fAfficherBordure('=', COL_CYAN);
        fputs("Votre choix (1-6) : ", stdout);
        fflush(stdout);

        if (!fLireSaisie(sBuf, TAILLE_SAISIE)) {
            return 1;
        }

        iChoix = atoi(sBuf);
        switch (iChoix) {
            case 1:
                return 1;
            case 2:
                fAfficherStatsCoureurs(pEtat);
                fAttendreTouche();
                break;
            case 3:
                fAfficherEvenementsActifs(pEtat);
                fAttendreTouche();
                break;
            case 4:
                fAfficherPelotonComplet(pEtat);
                fAttendreTouche();
                break;
            case 5:
                fAfficherLigne(COL_JAUNE "\n=== JEU EN PAUSE ===" COL_RESET);
                fAttendreTouche();
                break;
            case 6:
                if (fDemanderConfirmation("Sauvegarder et quitter la partie ? (o/n) : ")) {
                    fSauvegarderPartie(pEtat, CHEMIN_SAVE_BIN);
                    fLog(LOG_NIVEAU_INFO, "Partie sauvegardee et quittee par le joueur.");
                    return 0;
                }
                break;
            default:
                fAfficherLigne(COL_ROUGE "Choix invalide. Entrez un chiffre entre 1 et 6." COL_RESET);
                break;
        }
    }
}

/* ===== Saisie utilisateur ===== */

int fDemanderChoixCoureur(EtatCourse *pEtat)
{
    char sBuf[TAILLE_SAISIE];
    int  iChoix;
    int  i;
    int  iDispo = 0;

    if (pEtat == NULL) return -1;

    for (i = 0; i < NB_COUREURS; i++) {
        if (pEtat->coureurs[i].bDisponible && !pEtat->coureurs[i].bAbandonne) {
            iDispo++;
        }
    }

    if (iDispo == 0) {
        fAfficherLigne(COL_ROUGE "\nAucun coureur n'est disponible ! Penalite d'equipe..." COL_RESET);
        fAttendreTouche();
        return -2;
    }

    while (1) {
        fputs("\nAffecter quel coureur ? (1-4, ou M pour Menu) : ", stdout);
        fflush(stdout);

        if (!fLireSaisie(sBuf, TAILLE_SAISIE)) {
            return -1;
        }

        if (sBuf[0] == 'm' || sBuf[0] == 'M' ||
            (sBuf[0] == '0' && sBuf[1] == '\0')) {
            if (!fGererMenuInGame(pEtat)) {
                return -1;
            }
            if (pEtat->iIdxEvtActuel < pEtat->pListeEvts->iNb) {
                fAfficherEvenement(&pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel],
                                   pEtat->iTourActuel + 1,
                                   pEtat->difficulte.iNbTours);
                fAfficherCoureursDispo(pEtat,
                                       &pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel]);
            }
            continue;
        }

        iChoix = atoi(sBuf);
        if (iChoix < 1 || iChoix > NB_COUREURS) {
            fAfficherLigne(COL_ROUGE "Choix invalide. Entrez 1, 2, 3, 4 ou M." COL_RESET);
            continue;
        }

        if (pEtat->coureurs[iChoix - 1].bAbandonne) {
            fAfficherLigne(COL_ROUGE "Ce coureur a abandonne la course !" COL_RESET);
            continue;
        }

        if (!pEtat->coureurs[iChoix - 1].bDisponible) {
            fAfficherLigne(COL_JAUNE "Ce coureur est deja en mission / aux stands !" COL_RESET);
            continue;
        }

        return iChoix - 1;
    }
}

int fDemanderChoixSoutien(EtatCourse *pEtat, int iIdxPrincipal)
{
    char sBuf[200];
    int  iChoix;
    int  i;
    int  iDispo = 0;
    int  iNumPrinc;

    if (pEtat == NULL) return -1;
    iNumPrinc = pEtat->coureurs[iIdxPrincipal].iNumero;

    for (i = 0; i < NB_COUREURS; i++) {
        if (i != iIdxPrincipal &&
            pEtat->coureurs[i].bDisponible &&
            !pEtat->coureurs[i].bAbandonne) {
            iDispo++;
        }
    }

    if (iDispo == 0) {
        return -1; /* Pas de soutien possible */
    }

    fAfficherLigne(COL_MAGENTA "\n[DUO POSSIBLE] Envoyer un coequipier en soutien ? (immobilise 1 tour)" COL_RESET);
    for (i = 0; i < NB_COUREURS; i++) {
        if (i != iIdxPrincipal &&
            pEtat->coureurs[i].bDisponible &&
            !pEtat->coureurs[i].bAbandonne) {
            int iNumSec = pEtat->coureurs[i].iNumero;
            const char *sAff = COL_CYAN "[Soutien +1]" COL_RESET;
            if ((iNumPrinc == 95 && iNumSec == 51) || (iNumPrinc == 51 && iNumSec == 95)) {
                sAff = COL_VERT "[SYNERGIE +3 : Mentor/Eleve]" COL_RESET;
            } else if ((iNumPrinc == 95 && iNumSec == 27) || (iNumPrinc == 27 && iNumSec == 95)) {
                sAff = COL_ROUGE_VIF "[CLASH D'EGO -2 : Rivalite]" COL_RESET;
            }
            sprintf(sBuf, "  [%d] %-19s #%02d -> %s",
                    i + 1, pEtat->coureurs[i].sNom, iNumSec, sAff);
            fAfficherLigne(sBuf);
        }
    }
    fAfficherLigne("  [0] Rester en Solo (aucun soutien)");

    fputs("Choix soutien (1-4, ou 0 pour Solo) : ", stdout);
    fflush(stdout);

    if (!fLireSaisie(sBuf, TAILLE_SAISIE)) return -1;

    iChoix = atoi(sBuf);
    if (iChoix <= 0 || iChoix > NB_COUREURS) return -1;
    if (iChoix - 1 == iIdxPrincipal) return -1;
    if (!pEtat->coureurs[iChoix - 1].bDisponible ||
        pEtat->coureurs[iChoix - 1].bAbandonne) {
        return -1;
    }

    return iChoix - 1;
}

ApprocheTactique fDemanderApproche(void)
{
    char sBuf[TAILLE_SAISIE];
    int  iChoix;

    fAfficherLigne("\nApproche tactique :");
    fAfficherLigne("  " COL_VERT "[1] Prudent  " COL_RESET " (+2 reussite, gain reduit, faible usure)");
    fAfficherLigne("  " COL_JAUNE "[2] Equilibre" COL_RESET " (Standard)");
    fAfficherLigne("  " COL_ROUGE_VIF "[3] Agressif " COL_RESET " (-2 reussite, gros gain, forte usure)");
    fputs("Approche (1-3, defaut 2) : ", stdout);
    fflush(stdout);

    if (!fLireSaisie(sBuf, TAILLE_SAISIE)) {
        return APPROCHE_EQUILIBRE;
    }

    iChoix = atoi(sBuf);
    if (iChoix == 1) return APPROCHE_PRUDENT;
    if (iChoix == 3) return APPROCHE_AGRESSIF;
    return APPROCHE_EQUILIBRE;
}

int fDemanderConfirmation(const char *sMessage)
{
    char sBuf[TAILLE_SAISIE];

    if (sMessage != NULL) {
        fputs(sMessage, stdout);
        fflush(stdout);
    }

    if (!fLireSaisie(sBuf, TAILLE_SAISIE)) {
        return 0;
    }

    return (sBuf[0] == 'o' || sBuf[0] == 'O' ||
            sBuf[0] == 'y' || sBuf[0] == 'Y');
}

int fGererFinPartie(const EtatCourse *pEtat)
{
    char sBuf[TAILLE_SAISIE];
    int  iChoix = -1;

    while (1) {
        fAfficherBordure('=', COL_CYAN);
        fAfficherLigne("  [1] Rejouer une nouvelle course");
        fAfficherLigne("  [2] Voir le classement complet des 43 voitures");
        fAfficherLigne("  [0] Quitter le jeu");
        fAfficherBordure('=', COL_CYAN);
        fputs("Votre choix : ", stdout);
        fflush(stdout);

        if (!fLireSaisie(sBuf, TAILLE_SAISIE)) {
            return 0;
        }

        if (sBuf[0] == '0' && sBuf[1] == '\0') {
            return 0; /* Quitter */
        }

        iChoix = atoi(sBuf);
        if (iChoix == 1) {
            return 1; /* Rejouer */
        } else if (iChoix == 2) {
            fAfficherPelotonComplet(pEtat);
            fAttendreTouche();
        } else {
            fAfficherLigne(COL_ROUGE "Choix invalide. Entrez 1, 2 ou 0." COL_RESET);
        }
    }
}
