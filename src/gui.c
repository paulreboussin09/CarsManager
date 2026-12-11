/**
 * @file gui.c
 * @brief Interface graphique "Piston Cup Live Racing Broadcast" avec Raylib.
 *
 * Rendu 60 FPS anti-aliase (MSAA 4x) :
 *  - Bandeau superieur TV (voyant LIVE, tour, score, difficulte, 43 voitures)
 *  - Panneau gauche : 4 cartes telemetrie pilotes avec voitures vectorielles
 *  - Panneau central : bandeau alerte colore, Duo, approche & Radio Doc Hudson
 *  - Panneau droit : mini-circuit ovale anime + Timing Tower des 43 voitures
 *  - Modals integres (Stats & Affinites, Peloton 43, Pause, Quitter)
 */

#include "gui.h"
#include "course.h"
#include "coureurs.h"
#include "evenements.h"
#include "difficulte.h"
#include "sauvegarde.h"
#include "fileManager.h"
#include "logger.h"
#include "stringManager.h"

#include <raylib.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===== Dimensions ===== */
#define WIN_LARGEUR  1280
#define WIN_HAUTEUR   780

/* ===== Palette "Piston Cup Live Racing Broadcast" ===== */
#define C_NOIR        (Color){ 11,  13,  18, 255}
#define C_ANTHRACITE  (Color){ 20,  24,  33, 255}
#define C_PANNEAU     (Color){ 27,  32,  44, 255}
#define C_CARTE       (Color){ 34,  41,  56, 255}
#define C_CARTE_HOV   (Color){ 44,  54,  74, 255}
#define C_CARTE_SEL   (Color){ 52,  64,  88, 255}
#define C_BORDURE     (Color){ 58,  69,  92, 255}

#define C_ROUGE       (Color){225,   6,   0, 255}
#define C_ROUGE_FONCE (Color){ 90,  16,  18, 255}
#define C_OR          (Color){245, 184,  46, 255}
#define C_OR_FONCE    (Color){ 85,  62,  16, 255}
#define C_BLANC       (Color){248, 250, 252, 255}
#define C_BLEU        (Color){  0, 168, 255, 255}
#define C_BLEU_FONCE  (Color){ 14,  56,  88, 255}
#define C_VERT        (Color){ 34, 197,  94, 255}
#define C_VERT_FONCE  (Color){ 18,  68,  42, 255}
#define C_ORANGE      (Color){249, 115,  22, 255}
#define C_GRIS        (Color){148, 163, 184, 255}
#define C_ARGENT      (Color){203, 213, 225, 255}
#define C_BRONZE      (Color){205, 127,  50, 255}
#define C_VIOLET      (Color){168,  85, 247, 255}

typedef enum {
    ECRAN_ACCUEIL = 0,
    ECRAN_COURSE  = 1,
    ECRAN_FIN     = 2
} EcranGUI;

typedef enum {
    MODAL_AUCUN = 0,
    MODAL_STATS,
    MODAL_PELOTON,
    MODAL_PAUSE,
    MODAL_QUITTER
} ModalGUI;

typedef struct {
    EcranGUI         ecran;
    ModalGUI         modal;
    EtatCourse      *pEtat;
    int              iPiloteSel;
    int              iSoutienSel;
    ApprocheTactique approcheSel;
    int              bQuitterDemande;

    int              iPrevPosEquipe[NB_COUREURS];
    int              iPrevPosAdv[NB_ADVERSAIRES];
    int              iScrollPeloton;

    float            fFlashTimer;
    float            fTransitionTour;
    float            fTempsCourse;

    char             sRadioDoc[300];
    char             sCommentaireDoc[160];
    Color            colRadioDoc;
} AppRaylib;

static AppRaylib g_app;

/* ===== Helpers graphiques Raylib ===== */

static Color fCouleurPilote(int iNumero)
{
    switch (iNumero) {
        case 95: return C_ROUGE;                 /* Flash McQueen */
        case 44: return (Color){0, 200, 185, 255};/* Lewis Hamilton */
        case 27: return (Color){220, 45, 45, 255};/* Francesco Bernoulli */
        case 51: return C_OR;                    /* Cruz Ramirez */
        default: return C_BLEU;
    }
}

static void fDessinerPanneau(Rectangle rc, Color fond, Color bord, float epaisseur)
{
    DrawRectangleRounded(rc, 0.06f, 8, fond);
    if (epaisseur > 0.0f) {
        DrawRectangleRoundedLinesEx(rc, 0.06f, 8, epaisseur, bord);
    }
}

static int fBouton(Rectangle rc, const char *sLabel, Color fond, Color bord,
                   Color txtCol, int fontSize, int bEnabled)
{
    Vector2 m      = GetMousePosition();
    int     bHover = (bEnabled && g_app.modal == MODAL_AUCUN && CheckCollisionPointRec(m, rc));
    int     bClick = (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
    Color   cFond  = bEnabled ? (bHover ? ColorBrightness(fond, 0.22f) : fond) : (Color){28, 32, 42, 255};
    Color   cBord  = bEnabled ? (bHover ? C_BLANC : bord) : C_BORDURE;
    Color   cTxt   = bEnabled ? txtCol : C_GRIS;
    int     tw;

    DrawRectangleRounded(rc, 0.18f, 8, cFond);
    DrawRectangleRoundedLinesEx(rc, 0.18f, 8, bHover ? 2.0f : 1.5f, cBord);

    tw = MeasureText(sLabel, fontSize);
    DrawText(sLabel,
             (int)(rc.x + (rc.width - tw) * 0.5f),
             (int)(rc.y + (rc.height - fontSize) * 0.5f),
             fontSize, cTxt);

    return bClick;
}

static int fBoutonModal(Rectangle rc, const char *sLabel, Color fond, Color bord, Color txtCol)
{
    Vector2 m      = GetMousePosition();
    int     bHover = CheckCollisionPointRec(m, rc);
    int     bClick = (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
    Color   cFond  = bHover ? ColorBrightness(fond, 0.22f) : fond;
    int     tw     = MeasureText(sLabel, 16);

    DrawRectangleRounded(rc, 0.18f, 8, cFond);
    DrawRectangleRoundedLinesEx(rc, 0.18f, 8, bHover ? 2.0f : 1.5f, bHover ? C_BLANC : bord);
    DrawText(sLabel,
             (int)(rc.x + (rc.width - tw) * 0.5f),
             (int)(rc.y + (rc.height - 16) * 0.5f),
             16, txtCol);
    return bClick;
}

static void fDessinerJaugeSegmentee(float x, float y, float w, float h, int iPct)
{
    int   iSeg = 10;
    int   iActifs;
    int   i;
    float segW = (w - (iSeg - 1) * 2.0f) / iSeg;
    Color col;

    if (iPct < 0) iPct = 0;
    if (iPct > 100) iPct = 100;

    col     = (iPct >= 60) ? C_VERT : (iPct >= 30 ? C_ORANGE : C_ROUGE);
    iActifs = (iPct * iSeg + 9) / 10;
    if (iPct > 0 && iActifs == 0) iActifs = 1;
    if (iActifs > iSeg) iActifs = iSeg;

    for (i = 0; i < iSeg; i++) {
        Color c = (i < iActifs) ? col : (Color){42, 49, 66, 255};
        DrawRectangleRounded((Rectangle){x + i * (segW + 2.0f), y, segW, h}, 0.25f, 4, c);
    }
}

static void fDessinerVoiture(float x, float y, Color col, int bRouesTournent)
{
    float pulse = bRouesTournent ? sinf((float)GetTime() * 14.0f) * 1.0f : 0.0f;

    /* Aileron arriere */
    DrawRectangle((int)x, (int)(y + 6), 8, 3, col);
    DrawRectangle((int)(x + 3), (int)(y + 9), 2, 5, C_GRIS);

    /* Carrosserie aerodynamique */
    DrawRectangleRounded((Rectangle){x + 4, y + 10, 58, 10}, 0.4f, 6, col);
    DrawRectangleRounded((Rectangle){x + 18, y + 4, 28, 10}, 0.5f, 6, col);

    /* Pare-brise */
    DrawRectangleRounded((Rectangle){x + 24, y + 6, 18, 6}, 0.4f, 4, (Color){185, 225, 255, 255});

    /* Roues */
    DrawCircle((int)(x + 15), (int)(y + 21 + pulse * 0.3f), 6.5f, C_NOIR);
    DrawCircle((int)(x + 15), (int)(y + 21 + pulse * 0.3f), 2.5f, C_ARGENT);
    DrawCircle((int)(x + 50), (int)(y + 21 - pulse * 0.3f), 6.5f, C_NOIR);
    DrawCircle((int)(x + 50), (int)(y + 21 - pulse * 0.3f), 2.5f, C_ARGENT);
}

static void fSauverPositionsPrecedentes(const EtatCourse *pEtat)
{
    int i;
    if (pEtat == NULL) return;
    for (i = 0; i < NB_COUREURS; i++) {
        g_app.iPrevPosEquipe[i] = pEtat->coureurs[i].iPosition;
    }
    for (i = 0; i < NB_ADVERSAIRES; i++) {
        g_app.iPrevPosAdv[i] = pEtat->adversaires[i].iPosition;
    }
}

/* ===== Logique d'action ===== */

static void fDemarrerNouvellePartie(NiveauDifficulte niveau)
{
    if (g_app.pEtat != NULL) {
        fLibererCourse(g_app.pEtat);
    }
    fInitLogger();
    g_app.pEtat           = fInitialiserCourse(niveau);
    g_app.iPiloteSel      = -1;
    g_app.iSoutienSel     = -1;
    g_app.approcheSel     = APPROCHE_EQUILIBRE;
    g_app.iScrollPeloton  = 0;
    g_app.fFlashTimer     = 0.0f;
    g_app.fTransitionTour = 1.2f;
    g_app.modal           = MODAL_AUCUN;
    g_app.ecran           = ECRAN_COURSE;
    g_app.colRadioDoc     = C_BLEU;
    fCopyString(g_app.sRadioDoc,
        "\"Ici Doc Hudson au muret des stands. Les moteurs rugissent, gardez un oeil sur les pneus et choisissez le bon pilote !\"");
    fCopyString(g_app.sCommentaireDoc,
        "Cliquez sur une carte pilote a gauche pour le selectionner.");

    if (g_app.pEtat != NULL) {
        fSauverPositionsPrecedentes(g_app.pEtat);
        fEcrireEnteteHistorique(g_app.pEtat);
    }
}

static void fValiderActionTour(int bIgnorer)
{
    EtatCourse *pEtat = g_app.pEtat;
    Evenement  *pEvt;
    int         iTourCourant;

    if (pEtat == NULL || pEtat->iIdxEvtActuel >= pEtat->pListeEvts->iNb) return;

    fSauverPositionsPrecedentes(pEtat);

    pEvt         = &pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel];
    iTourCourant = pEtat->iTourActuel + 1;

    if (bIgnorer) {
        fPenaliserEvenementIgnore(pEtat, pEvt);
        fCopyString(g_app.sRadioDoc,
            "\"Personne de disponible a la radio ! On subit l'incident de plein fouet : -4 places et -5 pts d'equipe !\"");
        fCopyString(g_app.sCommentaireDoc, "Gardez au moins un pilote libre pour les urgences.");
        g_app.colRadioDoc = C_ROUGE;
        g_app.fFlashTimer = 1.8f;
    } else {
        int      iRes = fAffecterCoureur(pEtat, g_app.iPiloteSel,
                                         g_app.iSoutienSel, g_app.approcheSel);
        Coureur *c    = &pEtat->coureurs[g_app.iPiloteSel];
        fEcrireEvenementHistorique(pEvt, c, iRes, iTourCourant);

        if (iRes == RESULTAT_SUCCES) {
            sprintf(g_app.sRadioDoc,
                    "\"Superbe manoeuvre, %s ! Tu remontes en P%02d/43 sur '%s'. Continue comme ca !\"",
                    c->sNom, c->iPosition, fNomTypeEvenement(pEvt->type));
            fCopyString(g_app.sCommentaireDoc, "Doc Hudson approuve depuis le pit wall (+pts equipe).");
            g_app.colRadioDoc = C_VERT;
        } else if (iRes == RESULTAT_PARTIEL) {
            sprintf(g_app.sRadioDoc,
                    "\"Bien rattrape %s, tu limites la casse en P%02d/43. On garde le cap.\"",
                    c->sNom, c->iPosition);
            fCopyString(g_app.sCommentaireDoc, "Resultat neutre : aucune place perdue.");
            g_app.colRadioDoc = C_OR;
        } else {
            sprintf(g_app.sRadioDoc,
                    "\"Alerte radio ! %s est en difficulte sur '%s' -> P%02d/43 (%s) !\"",
                    c->sNom, fNomTypeEvenement(pEvt->type), c->iPosition,
                    c->bAbandonne ? "ABANDON" : fNomEtatMental(c->etatMental));
            fCopyString(g_app.sCommentaireDoc,
                c->bAbandonne ? "Voiture hors course !" : "Un passage aux stands calmera son etat mental.");
            g_app.colRadioDoc = C_ROUGE;
        }
        g_app.fFlashTimer = 1.8f;
    }

    pEtat->iIdxEvtActuel++;
    g_app.iPiloteSel  = -1;
    g_app.iSoutienSel = -1;

    if (pEtat->iIdxEvtActuel >= pEtat->pListeEvts->iNb ||
        pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel].iTour != iTourCourant) {
        fAvancerTour(pEtat);
        g_app.fTransitionTour = 1.2f;
    }

    if (fEstTerminee(pEtat)) {
        fEcrireResultatFinal(pEtat);
        fSauvegarderPartie(pEtat, CHEMIN_SAVE_BIN);
        g_app.ecran = ECRAN_FIN;
    }
}

/* ===== Ecran 1 : Accueil ===== */

static void fRenduAccueil(void)
{
    float t = (float)GetTime();
    int   i;

    /* Voitures decoratives animees en arriere-plan */
    for (i = 0; i < 4; i++) {
        float xCar = fmodf(t * (120.0f + i * 35.0f) + i * 320.0f, WIN_LARGEUR + 160.0f) - 80.0f;
        float yCar = 690.0f + i * 18.0f;
        DrawRectangle(0, (int)yCar + 14, WIN_LARGEUR, 1, (Color){30, 35, 48, 255});
        fDessinerVoiture(xCar, yCar - 10.0f, fCouleurPilote((i == 0) ? 95 : (i == 1) ? 44 : (i == 2) ? 27 : 51), 1);
    }

    /* Bandeau titre */
    fDessinerPanneau((Rectangle){170, 60, 940, 175}, C_PANNEAU, C_ROUGE, 2.5f);
    DrawRectangle(174, 62, 932, 7, C_ROUGE);

    fDessinerVoiture(215, 118, C_ROUGE, 1);
    fDessinerVoiture(1000, 118, C_OR, 1);

    {
        const char *sT1 = "PISTON CUP  •  LIVE RACING BROADCAST";
        const char *sT2 = "POSTE DE COMMANDEMENT RADIATOR SPRINGS — DOC HUDSON";
        const char *sT3 = "\"Braquer a droite pour tourner a gauche !\"";
        DrawText(sT1, (WIN_LARGEUR - MeasureText(sT1, 30)) / 2, 90, 30, C_OR);
        DrawText(sT2, (WIN_LARGEUR - MeasureText(sT2, 18)) / 2, 138, 18, C_BLANC);
        DrawText(sT3, (WIN_LARGEUR - MeasureText(sT3, 16)) / 2, 174, 16, C_BLEU);
    }

    /* Panneau principal */
    fDessinerPanneau((Rectangle){170, 260, 940, 385}, C_PANNEAU, C_BORDURE, 1.5f);
    DrawText("43 voitures sur la grille du Florida 500. Vous dirigez les 4 bolides de l'ecurie (#95, #44, #27, #51).",
             205, 288, 17, C_ARGENT);
    DrawText("Repondez aux appels radio, gerez les duos et l'usure, et menez Radiator Springs sur le podium !",
             205, 314, 17, C_ARGENT);

    DrawText("CHOISISSEZ VOTRE CATEGORIE DE COURSE :", 205, 365, 18, C_OR);

    if (fBouton((Rectangle){205, 410, 270, 78}, "ROOKIE\n5 tours • P5-P15", C_VERT_FONCE, C_VERT, C_BLANC, 18, 1)) {
        fDemarrerNouvellePartie(DIFFICULTE_ROOKIE);
    }
    if (fBouton((Rectangle){505, 410, 270, 78}, "PRO\n10 tours • P12-P28", C_OR_FONCE, C_OR, C_BLANC, 18, 1)) {
        fDemarrerNouvellePartie(DIFFICULTE_PRO);
    }
    if (fBouton((Rectangle){805, 410, 270, 78}, "LEGEND\n12 tours • P25-P41", C_ROUGE_FONCE, C_ROUGE, C_BLANC, 18, 1)) {
        fDemarrerNouvellePartie(DIFFICULTE_LEGEND);
    }

    if (fFichierExiste(CHEMIN_SAVE_BIN)) {
        if (fBouton((Rectangle){440, 525, 400, 48}, "REPRENDRE LA DERNIERE SAUVEGARDE",
                    C_BLEU_FONCE, C_BLEU, C_BLANC, 17, 1)) {
            fInitLogger();
            g_app.pEtat = fInitialiserCourse(DIFFICULTE_PRO);
            if (g_app.pEtat != NULL && fChargerPartie(g_app.pEtat, CHEMIN_SAVE_BIN)) {
                g_app.ecran = ECRAN_COURSE;
                fSauverPositionsPrecedentes(g_app.pEtat);
                fCopyString(g_app.sRadioDoc, "\"Sauvegarde chargee. Tout le monde en piste !\"");
                fCopyString(g_app.sCommentaireDoc, "Reprise de la course en direct.");
                g_app.colRadioDoc = C_VERT;
            } else {
                if (g_app.pEtat != NULL) {
                    fLibererCourse(g_app.pEtat);
                    g_app.pEtat = NULL;
                }
            }
        }
    }
}

/* ===== Ecran 2 : Course Live Broadcast ===== */

static void fRenduCourse(void)
{
    EtatCourse *pEtat = g_app.pEtat;
    float       t     = (float)GetTime();
    int         bPulse = (sinf(t * 6.0f) > 0.0f);
    int         i;

    if (pEtat == NULL) return;

    /* Gestion molette sur la Timing Tower */
    if (g_app.modal == MODAL_AUCUN) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            g_app.iScrollPeloton -= (int)(wheel * 3.0f);
            if (g_app.iScrollPeloton < 0) g_app.iScrollPeloton = 0;
            if (g_app.iScrollPeloton > 25) g_app.iScrollPeloton = 25;
        }
    }

    /* A. BANDEAU SUPERIEUR TV */
    fDessinerPanneau((Rectangle){12, 10, WIN_LARGEUR - 24, 66}, C_ANTHRACITE, C_ROUGE, 2.0f);
    DrawRectangle(14, 12, 10, 62, C_ROUGE);

    if (bPulse) {
        DrawCircle(40, 32, 6.0f, C_ROUGE);
    }
    DrawText("LIVE", 54, 24, 16, C_ROUGE);
    DrawText("PISTON CUP", 110, 17, 24, C_BLANC);
    DrawText(TextFormat("CATEGORIE : %s", pEtat->difficulte.sNom), 110, 46, 13, C_OR);

    /* Cartouche Tour */
    fDessinerPanneau((Rectangle){310, 18, 185, 50}, C_CARTE, C_BORDURE, 1.0f);
    DrawText(TextFormat("TOUR %d / %d", pEtat->iTourActuel + 1, pEtat->difficulte.iNbTours),
             325, 23, 17, C_BLANC);
    DrawRectangle(322, 48, 160, 7, (Color){42, 49, 66, 255});
    DrawRectangle(322, 48, 160 * (pEtat->iTourActuel + 1) / pEtat->difficulte.iNbTours, 7, C_OR);

    /* Cartouche Score */
    fDessinerPanneau((Rectangle){505, 18, 130, 50}, C_CARTE, C_BORDURE, 1.0f);
    DrawText("SCORE EQUIPE", 522, 22, 12, C_GRIS);
    DrawText(TextFormat("%d PTS", pEtat->iScoreEquipe), 535, 39, 18, C_VERT);

    /* Cartouche Grille */
    fDessinerPanneau((Rectangle){645, 18, 115, 50}, C_CARTE, C_BORDURE, 1.0f);
    DrawText("GRILLE", 678, 22, 12, C_GRIS);
    DrawText("43 VOITURES", 656, 40, 14, C_BLEU);

    /* Boutons menu haut */
    if (fBouton((Rectangle){774, 22, 138, 42}, "Stats & Affinites", C_CARTE, C_BLEU, C_BLANC, 14, 1)) {
        g_app.modal = MODAL_STATS;
    }
    if (fBouton((Rectangle){920, 22, 102, 42}, "Peloton 43", C_CARTE, C_OR, C_BLANC, 14, 1)) {
        g_app.modal = MODAL_PELOTON;
    }
    if (fBouton((Rectangle){1030, 22, 80, 42}, "Pause", C_CARTE, C_GRIS, C_BLANC, 14, 1)) {
        g_app.modal = MODAL_PAUSE;
    }
    if (fBouton((Rectangle){1118, 22, 136, 42}, "Sauv / Quitter", C_ROUGE_FONCE, C_ROUGE, C_BLANC, 14, 1)) {
        g_app.modal = MODAL_QUITTER;
    }

    /* B. PANNEAU GAUCHE : EQUIPE RADIATOR SPRINGS (4 CARTES) */
    fDessinerPanneau((Rectangle){12, 86, 376, 680}, C_PANNEAU, C_BORDURE, 1.0f);
    DrawText("EQUIPE RADIATOR SPRINGS", 24, 96, 16, C_OR);

    {
        const Evenement *pEvtCur = (pEtat->iIdxEvtActuel < pEtat->pListeEvts->iNb)
                                   ? &pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel] : NULL;

        for (i = 0; i < NB_COUREURS; i++) {
            const Coureur *c = &pEtat->coureurs[i];
            float y = 124.0f + i * 158.0f;
            Rectangle rcCard = {22, y, 356, 148};
            int bDispo  = (c->bDisponible && !c->bAbandonne);
            int bHover  = (bDispo && g_app.modal == MODAL_AUCUN &&
                           CheckCollisionPointRec(GetMousePosition(), rcCard));
            int bSel    = (g_app.iPiloteSel == i);
            int iPneus  = 100 - c->iUsure;
            int iDelta  = g_app.iPrevPosEquipe[i] - c->iPosition;
            Color colCar = fCouleurPilote(c->iNumero);

            fDessinerPanneau(rcCard,
                             bSel ? C_CARTE_SEL : (bHover ? C_CARTE_HOV : C_CARTE),
                             bSel ? C_OR : (bHover ? C_BLEU : C_BORDURE),
                             bSel ? 2.5f : 1.0f);

            /* Clic sur la carte pour selectionner */
            if (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                g_app.iPiloteSel  = i;
                g_app.iSoutienSel = -1;
            }

            /* Bande couleur equipe */
            DrawRectangle(23, (int)y + 6, 6, 136, colCar);

            /* Illustration voiture + numero */
            fDessinerVoiture(38, y + 10, colCar, bDispo);
            DrawText(TextFormat("#%02d", c->iNumero), 112, (int)y + 8, 24, C_OR);

            /* Nom & Position */
            DrawText(c->sNom, 168, (int)y + 10, 16, C_BLANC);
            DrawText(TextFormat("P%02d", c->iPosition), 334, (int)y + 8, 19, C_BLANC);
            if (iDelta != 0 && !c->bAbandonne) {
                DrawText(TextFormat("%s%d", (iDelta > 0) ? "+" : "", iDelta),
                         340, (int)y + 28, 13, (iDelta > 0) ? C_VERT : C_ROUGE);
            }

            /* Stats avec surbrillance de la stat cle */
            {
                const char *sCle = pEvtCur ? pEvtCur->sStatCle : "";
                DrawText(TextFormat("VIT:%d", c->stats.iVitesse), 168, (int)y + 32, 12,
                         (fCompareString(sCle, "vitesse") == 0) ? C_OR : C_BLEU);
                DrawText(TextFormat("END:%d", c->stats.iEndurance), 214, (int)y + 32, 12,
                         (fCompareString(sCle, "endurance") == 0) ? C_OR : C_BLEU);
                DrawText(TextFormat("TEC:%d", c->stats.iTechnique), 262, (int)y + 32, 12,
                         (fCompareString(sCle, "technique") == 0) ? C_OR : C_BLEU);
                DrawText(TextFormat("MEN:%d", c->stats.iMental), 308, (int)y + 32, 12,
                         (fCompareString(sCle, "mental") == 0) ? C_OR : C_BLEU);
            }

            /* Jauges Pneus & Carburant */
            DrawText(TextFormat("PNEUS %3d%%", iPneus), 38, (int)y + 58, 12,
                     (iPneus < 30 && bPulse) ? C_ROUGE : C_ARGENT);
            fDessinerJaugeSegmentee(122, y + 59, 132, 11, iPneus);

            DrawText(TextFormat("CARBU %3d%%", c->iCarburant), 38, (int)y + 80, 12, C_ARGENT);
            fDessinerJaugeSegmentee(122, y + 81, 132, 11, c->iCarburant);

            /* Badge etat */
            if (c->bAbandonne) {
                DrawText("ABANDON", 285, (int)y + 58, 14, C_ROUGE);
            } else if (!c->bDisponible) {
                DrawText(TextFormat("MISSION (%dt)", c->iToursMissionRestants), 266, (int)y + 58, 13, C_ORANGE);
                DrawText(c->sMission, 38, (int)y + 112, 12, C_ORANGE);
            } else {
                DrawText(bSel ? "ACTIF" : "DISPO", 315, (int)y + 58, 14, bSel ? C_OR : C_VERT);
                DrawText(TextFormat("Mental : %s", fNomEtatMental(c->etatMental)), 38, (int)y + 112, 12,
                         (c->etatMental == MENTAL_OK) ? C_GRIS : C_ROUGE);
            }

            if (bDispo) {
                DrawText(bSel ? "[SELECTIONNE]" : "Cliquer pour choisir",
                         235, (int)y + 112, 12, bSel ? C_OR : C_GRIS);
            }
        }
    }

    /* C. PANNEAU CENTRAL : EVENEMENT, DECISIONS & RADIO DOC HUDSON */
    fDessinerPanneau((Rectangle){398, 86, 540, 680}, C_PANNEAU,
                     (g_app.fTransitionTour > 0.0f) ? C_OR : C_BORDURE,
                     (g_app.fTransitionTour > 0.0f) ? 2.5f : 1.0f);

    {
        int iDispoTotal = 0;
        for (i = 0; i < NB_COUREURS; i++) {
            if (pEtat->coureurs[i].bDisponible && !pEtat->coureurs[i].bAbandonne) iDispoTotal++;
        }

        if (pEtat->iIdxEvtActuel < pEtat->pListeEvts->iNb) {
            const Evenement *pEvt = &pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel];
            Color colBandeau = C_OR;

            switch (pEvt->type) {
                case EVT_DRAPEAU_ROUGE:
                case EVT_ACCROCHAGE:
                case EVT_MECANIQUE:     colBandeau = C_ROUGE;  break;
                case EVT_METEO:         colBandeau = C_BLEU;   break;
                case EVT_PIT_STOP_PNEU:
                case EVT_PIT_STOP_CARBU:colBandeau = C_OR;     break;
                case EVT_DEPASSEMENT:   colBandeau = C_ORANGE; break;
                case EVT_STRATEGIE:     colBandeau = C_VIOLET; break;
            }

            /* Bandeau d'alerte TV */
            fDessinerPanneau((Rectangle){412, 100, 512, 232}, C_CARTE, colBandeau, 2.0f);
            DrawRectangleRounded((Rectangle){414, 102, 508, 36}, 0.15f, 6, colBandeau);

            if (colBandeau.r == C_ROUGE.r && bPulse) {
                DrawCircle(430, 120, 6.0f, C_BLANC);
            }

            DrawText(TextFormat("%s  •  %s",
                                pEvt->bEstSecondaire ? "APPEL URGENT #2" : "EVENEMENT EN PISTE",
                                fNomTypeEvenement(pEvt->type)),
                     444, 111, 16, (colBandeau.r == C_OR.r && colBandeau.g == C_OR.g) ? C_NOIR : C_BLANC);

            /* Description */
            DrawText(pEvt->sDescription, 426, 152, 15, C_BLANC);

            /* Telemetrie evenement */
            DrawText(TextFormat("STAT CLE : %s", pEvt->sStatCle), 426, 224, 15, C_BLEU);
            DrawText("DIFFICULTE :", 615, 224, 15, C_GRIS);
            for (i = 0; i < 5; i++) {
                DrawRectangle(724 + i * 20, 227, 15, 11,
                              (i < pEvt->iDifficulte) ? C_OR : (Color){48, 56, 74, 255});
            }

            DrawText(TextFormat("Enjeu : Succes +%d places  |  Echec -%d places  |  Immo : %d tr(s)",
                                pEvt->iBonusPlaces,
                                (int)(pEvt->iMalusPlaces * pEtat->difficulte.fMultiEffet),
                                pEvt->iDureeMission),
                     426, 256, 13, C_ARGENT);

            if (pEvt->bAutoriseDuo) {
                DrawText("[DUO POSSIBLE] Flash+Cruz = +3 Synergie  |  Flash+Francesco = -2 Clash d'ego",
                         426, 286, 13, C_VIOLET);
            }

            /* Section 1 : Duo */
            DrawText("1. SOUTIEN DUO (si disponible) :", 414, 348, 14, C_GRIS);
            if (pEvt->bAutoriseDuo && g_app.iPiloteSel >= 0) {
                int iNumPrinc = pEtat->coureurs[g_app.iPiloteSel].iNumero;
                float bx = 414.0f;

                if (fBouton((Rectangle){bx, 372, 92, 34}, "SOLO (+0)",
                            (g_app.iSoutienSel == -1) ? C_BLEU : C_CARTE, C_BLEU,
                            (g_app.iSoutienSel == -1) ? C_NOIR : C_BLANC, 13, 1)) {
                    g_app.iSoutienSel = -1;
                }
                bx += 98.0f;

                for (i = 0; i < NB_COUREURS; i++) {
                    const Coureur *c = &pEtat->coureurs[i];
                    if (i != g_app.iPiloteSel && c->bDisponible && !c->bAbandonne) {
                        Color cAff = C_BLEU;
                        const char *sAff = "+1";
                        if ((iNumPrinc == 95 && c->iNumero == 51) ||
                            (iNumPrinc == 51 && c->iNumero == 95)) {
                            cAff = C_VERT; sAff = "+3 SYN";
                        } else if ((iNumPrinc == 95 && c->iNumero == 27) ||
                                   (iNumPrinc == 27 && c->iNumero == 95)) {
                            cAff = C_ROUGE; sAff = "-2 CLASH";
                        }
                        if (fBouton((Rectangle){bx, 372, 126, 34},
                                    TextFormat("#%d (%s)", c->iNumero, sAff),
                                    (g_app.iSoutienSel == i) ? cAff : C_CARTE, cAff,
                                    (g_app.iSoutienSel == i) ? C_NOIR : C_BLANC, 13, 1)) {
                            g_app.iSoutienSel = i;
                        }
                        bx += 132.0f;
                    }
                }
            } else {
                DrawText(pEvt->bAutoriseDuo ? "Selectionnez d'abord un pilote a gauche."
                                            : "Intervention solo uniquement pour cet appel.",
                         414, 379, 14, C_GRIS);
            }
        }

        /* Section 2 : Approche tactique */
        DrawText("2. APPROCHE TACTIQUE :", 414, 420, 14, C_GRIS);
        if (fBouton((Rectangle){414, 444, 164, 40}, "PRUDENT (+2)",
                    (g_app.approcheSel == APPROCHE_PRUDENT) ? C_VERT_FONCE : C_CARTE,
                    C_VERT, (g_app.approcheSel == APPROCHE_PRUDENT) ? C_VERT : C_BLANC, 14, 1)) {
            g_app.approcheSel = APPROCHE_PRUDENT;
        }
        if (fBouton((Rectangle){586, 444, 164, 40}, "EQUILIBRE",
                    (g_app.approcheSel == APPROCHE_EQUILIBRE) ? C_OR_FONCE : C_CARTE,
                    C_OR, (g_app.approcheSel == APPROCHE_EQUILIBRE) ? C_OR : C_BLANC, 14, 1)) {
            g_app.approcheSel = APPROCHE_EQUILIBRE;
        }
        if (fBouton((Rectangle){758, 444, 164, 40}, "AGRESSIF (-2)",
                    (g_app.approcheSel == APPROCHE_AGRESSIF) ? C_ROUGE_FONCE : C_CARTE,
                    C_ROUGE, C_BLANC, 14, 1)) {
            g_app.approcheSel = APPROCHE_AGRESSIF;
        }

        /* Bouton d'action principal */
        if (iDispoTotal > 0) {
            if (fBouton((Rectangle){414, 498, 508, 48},
                        (g_app.iPiloteSel >= 0) ? "ENVOYER EN MISSION !" : "CHOISISSEZ UN PILOTE A GAUCHE",
                        C_ROUGE, C_OR, C_BLANC, 17, (g_app.iPiloteSel >= 0))) {
                fValiderActionTour(0);
            }
        } else {
            if (fBouton((Rectangle){414, 498, 508, 48},
                        "AUCUN PILOTE DISPONIBLE — CONTINUER",
                        C_ROUGE_FONCE, C_ROUGE, C_BLANC, 16, 1)) {
                fValiderActionTour(1);
            }
        }
    }

    /* Zone RADIO DOC HUDSON */
    {
        Color colRadioBord = C_BLEU;
        int   k;
        if (g_app.fFlashTimer > 0.0f && sinf(t * 16.0f) > 0.0f) {
            colRadioBord = g_app.colRadioDoc;
        }

        fDessinerPanneau((Rectangle){412, 562, 512, 188}, C_ANTHRACITE, colRadioBord, 2.0f);
        DrawRectangleRounded((Rectangle){414, 564, 508, 30}, 0.15f, 6, C_CARTE);
        DrawText("RADIO DOC HUDSON  •  PIT WALL", 426, 571, 15, C_OR);

        /* Egaliseur audio anime fluide 60 FPS */
        for (k = 0; k < 6; k++) {
            float hBar = 5.0f + fabsf(sinf(t * 5.0f + k * 0.9f)) * 13.0f;
            DrawRectangle(868 + k * 7, 588 - (int)hBar, 4, (int)hBar, C_VERT);
        }

        DrawText(g_app.sRadioDoc, 426, 606, 15, g_app.colRadioDoc);
        DrawText(g_app.sCommentaireDoc, 426, 712, 13, C_GRIS);
    }

    /* D. PANNEAU DROIT : MINI-CIRCUIT OVALE + TIMING TOWER (43 VOITURES) */
    fDessinerPanneau((Rectangle){948, 86, 320, 680}, C_PANNEAU, C_BORDURE, 1.0f);

    /* Mini-circuit ovale anime */
    fDessinerPanneau((Rectangle){958, 96, 300, 96}, C_ANTHRACITE, C_BORDURE, 1.0f);
    DrawText("PISTE LIVE (43)", 968, 102, 12, C_OR);
    {
        float cx = 1108.0f, cy = 148.0f, rx = 122.0f, ry = 32.0f;
        DrawEllipseLines((int)cx, (int)cy, rx, ry, C_GRIS);
        DrawEllipseLines((int)cx, (int)cy, rx - 10.0f, ry - 8.0f, (Color){50, 58, 76, 255});

        /* Rivaux en piste */
        for (i = 0; i < NB_ADVERSAIRES; i += 2) {
            float ang = t * 0.8f - (pEtat->adversaires[i].iPosition * 0.14f);
            float px  = cx + cosf(ang) * (rx - 5.0f);
            float py  = cy + sinf(ang) * (ry - 4.0f);
            DrawCircle((int)px, (int)py, 2.5f, C_ARGENT);
        }
        /* Nos 4 voitures en piste */
        for (i = 0; i < NB_COUREURS; i++) {
            if (!pEtat->coureurs[i].bAbandonne) {
                float ang = t * 0.8f - (pEtat->coureurs[i].iPosition * 0.14f);
                float px  = cx + cosf(ang) * (rx - 5.0f);
                float py  = cy + sinf(ang) * (ry - 4.0f);
                DrawCircle((int)px, (int)py, 4.5f, fCouleurPilote(pEtat->coureurs[i].iNumero));
                DrawCircleLines((int)px, (int)py, 5.5f, C_BLANC);
            }
        }
    }

    DrawText(TextFormat("TIMING TOWER  P%02d - P%02d",
                        1 + g_app.iScrollPeloton,
                        (18 + g_app.iScrollPeloton > 43) ? 43 : 18 + g_app.iScrollPeloton),
             960, 200, 14, C_OR);

    {
        int iStart = 1 + g_app.iScrollPeloton;
        int iLigne = 0;
        int iPos, j;

        for (iPos = iStart; iPos <= NB_TOTAL_PILOTES && iLigne < 18; iPos++) {
            int y = 224 + iLigne * 27;
            int bTrouve = 0;

            if (iPos == 1)      DrawRectangle(956, y, 304, 24, C_OR_FONCE);
            else if (iPos == 2) DrawRectangle(956, y, 304, 24, (Color){46, 52, 66, 255});
            else if (iPos == 3) DrawRectangle(956, y, 304, 24, (Color){66, 44, 28, 255});

            for (j = 0; j < NB_COUREURS; j++) {
                if (pEtat->coureurs[j].iPosition == iPos) {
                    int iDelta = g_app.iPrevPosEquipe[j] - iPos;
                    DrawRectangle(956, y, 304, 24, C_VERT_FONCE);
                    DrawRectangle(956, y, 4, 24, C_VERT);
                    DrawText(TextFormat("P%02d  %-18s #%02d",
                                        iPos, pEtat->coureurs[j].sNom, pEtat->coureurs[j].iNumero),
                             966, y + 5, 13, C_BLANC);
                    if (iDelta != 0) {
                        DrawText(TextFormat("%s%d", (iDelta > 0) ? "+" : "", iDelta),
                                 1228, y + 5, 13, (iDelta > 0) ? C_VERT : C_ROUGE);
                    }
                    bTrouve = 1;
                    break;
                }
            }

            if (!bTrouve) {
                for (j = 0; j < NB_ADVERSAIRES; j++) {
                    if (pEtat->adversaires[j].iPosition == iPos) {
                        Color colPos = (iPos == 1) ? C_OR : (iPos == 2) ? C_ARGENT :
                                       (iPos == 3) ? C_BRONZE : C_GRIS;
                        int iDelta = g_app.iPrevPosAdv[j] - iPos;

                        DrawText(TextFormat("P%02d", iPos), 964, y + 5, 13, colPos);
                        DrawText(TextFormat("%-19s #%02d",
                                            pEtat->adversaires[j].sNom,
                                            pEtat->adversaires[j].iNumero),
                                 998, y + 5, 13,
                                 pEtat->adversaires[j].bRivalPrincipal ? C_BLANC : C_ARGENT);
                        if (iDelta != 0) {
                            DrawText(TextFormat("%s%d", (iDelta > 0) ? "+" : "", iDelta),
                                     1228, y + 5, 13, (iDelta > 0) ? C_VERT : C_ROUGE);
                        }
                        break;
                    }
                }
            }
            iLigne++;
        }
    }

    if (fBouton((Rectangle){960, 720, 144, 34}, "Haut", C_CARTE, C_BORDURE, C_BLANC, 14, (g_app.iScrollPeloton > 0))) {
        g_app.iScrollPeloton -= 5;
        if (g_app.iScrollPeloton < 0) g_app.iScrollPeloton = 0;
    }
    if (fBouton((Rectangle){1112, 720, 144, 34}, "Bas", C_CARTE, C_BORDURE, C_BLANC, 14, (g_app.iScrollPeloton < 25))) {
        g_app.iScrollPeloton += 5;
        if (g_app.iScrollPeloton > 25) g_app.iScrollPeloton = 25;
    }
}

/* ===== Modals Raylib integres ===== */

static void fRenduModals(void)
{
    EtatCourse *pEtat = g_app.pEtat;
    int i;

    if (g_app.modal == MODAL_AUCUN || pEtat == NULL) return;

    DrawRectangle(0, 0, WIN_LARGEUR, WIN_HAUTEUR, (Color){0, 0, 0, 185});

    if (g_app.modal == MODAL_STATS) {
        fDessinerPanneau((Rectangle){180, 90, 920, 600}, C_PANNEAU, C_BLEU, 2.0f);
        DrawText("TELEMETRIE, DEFAUTS & AFFINITES DUO", 210, 112, 22, C_OR);

        for (i = 0; i < NB_COUREURS; i++) {
            const Coureur *c = &pEtat->coureurs[i];
            int y = 155 + i * 92;
            fDessinerPanneau((Rectangle){210, (float)y, 860, 82}, C_CARTE, fCouleurPilote(c->iNumero), 1.5f);
            fDessinerVoiture(225, (float)(y + 14), fCouleurPilote(c->iNumero), 1);
            DrawText(TextFormat("%s (#%02d)  |  P%02d/43  |  VIT:%d  END:%d  TEC:%d  MEN:%d  |  Mental: %s",
                                c->sNom, c->iNumero, c->iPosition,
                                c->stats.iVitesse, c->stats.iEndurance,
                                c->stats.iTechnique, c->stats.iMental,
                                fNomEtatMental(c->etatMental)),
                     310, y + 14, 15, C_BLANC);
            DrawText(TextFormat("Trait : %s", c->sDefaut), 310, y + 44, 14, C_ARGENT);
        }

        DrawText("AFFINITES DUO (Drapeau Rouge / Strategie) :", 210, 535, 16, C_VIOLET);
        DrawText("  - Flash McQueen (#95) + Cruz Ramirez (#51)        : SYNERGIE (+3)", 210, 562, 15, C_VERT);
        DrawText("  - Flash McQueen (#95) + Francesco Bernoulli (#27) : CLASH D'EGO (-2)", 210, 586, 15, C_ROUGE);
        DrawText("  - Autres combinaisons                             : SOUTIEN (+1)", 210, 610, 15, C_BLEU);

        if (fBoutonModal((Rectangle){540, 634, 200, 40}, "FERMER", C_BLEU_FONCE, C_BLEU, C_BLANC)) {
            g_app.modal = MODAL_AUCUN;
        }
    } else if (g_app.modal == MODAL_PELOTON) {
        int iPos, j, idx = 0;
        fDessinerPanneau((Rectangle){120, 60, 1040, 660}, C_PANNEAU, C_OR, 2.0f);
        DrawText("CLASSEMENT COMPLET DES 43 VOITURES", 150, 80, 22, C_OR);

        for (iPos = 1; iPos <= NB_TOTAL_PILOTES; iPos++) {
            int col = idx / 22;
            int row = idx % 22;
            int x   = 150 + col * 500;
            int y   = 120 + row * 24;

            for (j = 0; j < NB_COUREURS; j++) {
                if (pEtat->coureurs[j].iPosition == iPos) {
                    DrawText(TextFormat("P%02d | [EQUIPE] %s (#%02d)",
                                        iPos, pEtat->coureurs[j].sNom, pEtat->coureurs[j].iNumero),
                             x, y, 15, C_VERT);
                    idx++;
                    break;
                }
            }
            for (j = 0; j < NB_ADVERSAIRES; j++) {
                if (pEtat->adversaires[j].iPosition == iPos) {
                    DrawText(TextFormat("P%02d | %s (#%02d)",
                                        iPos, pEtat->adversaires[j].sNom, pEtat->adversaires[j].iNumero),
                             x, y, 14, pEtat->adversaires[j].bRivalPrincipal ? C_BLANC : C_GRIS);
                    idx++;
                    break;
                }
            }
        }

        if (fBoutonModal((Rectangle){540, 664, 200, 40}, "FERMER", C_OR_FONCE, C_OR, C_BLANC)) {
            g_app.modal = MODAL_AUCUN;
        }
    } else if (g_app.modal == MODAL_PAUSE) {
        fDessinerPanneau((Rectangle){410, 270, 460, 220}, C_PANNEAU, C_OR, 2.0f);
        DrawText("COURSE EN PAUSE", 535, 310, 24, C_OR);
        DrawText("Doc Hudson attend vos instructions.", 495, 355, 16, C_ARGENT);
        if (fBoutonModal((Rectangle){530, 410, 220, 46}, "REPRENDRE", C_VERT_FONCE, C_VERT, C_BLANC)) {
            g_app.modal = MODAL_AUCUN;
        }
    } else if (g_app.modal == MODAL_QUITTER) {
        fDessinerPanneau((Rectangle){390, 260, 500, 230}, C_PANNEAU, C_ROUGE, 2.0f);
        DrawText("SAUVEGARDER ET QUITTER ?", 485, 300, 22, C_BLANC);
        DrawText("Votre progression sera enregistree dans sauvegarde.bin.", 440, 345, 15, C_ARGENT);
        if (fBoutonModal((Rectangle){430, 405, 195, 46}, "OUI, QUITTER", C_ROUGE_FONCE, C_ROUGE, C_BLANC)) {
            fSauvegarderPartie(pEtat, CHEMIN_SAVE_BIN);
            g_app.bQuitterDemande = 1;
        }
        if (fBoutonModal((Rectangle){655, 405, 195, 46}, "ANNULER", C_CARTE, C_BORDURE, C_BLANC)) {
            g_app.modal = MODAL_AUCUN;
        }
    }
}

/* ===== Ecran 3 : Fin de course (Victoire / Defaite) ===== */

static void fRenduFin(void)
{
    EtatCourse *pEtat = g_app.pEtat;
    int         iLeader;
    int         iMeilleurePos = NB_TOTAL_PILOTES;
    int         bVictoire     = 0;
    int         i;

    if (pEtat == NULL) return;

    iLeader = fGetLeader(pEtat->coureurs);
    if (iLeader != -1) iMeilleurePos = pEtat->coureurs[iLeader].iPosition;
    bVictoire = (pEtat->iAbandonsCourse < NB_COUREURS && iMeilleurePos <= 3);

    fDessinerPanneau((Rectangle){170, 60, 940, 140}, C_PANNEAU, bVictoire ? C_OR : C_ROUGE, 2.5f);
    DrawRectangle(174, 62, 932, 8, bVictoire ? C_OR : C_ROUGE);

    {
        const char *sTitre = bVictoire ? "DRAPEAU A DAMIER  •  VICTOIRE SUR LE PODIUM !"
                                       : "DRAPEAU A DAMIER  •  DEFAITE HORS DU PODIUM";
        const char *sSub   = TextFormat("Meilleure position : P%02d / 43   •   Score Equipe : %d points",
                                        iMeilleurePos, pEtat->iScoreEquipe);
        DrawText(sTitre, (WIN_LARGEUR - MeasureText(sTitre, 28)) / 2, 92, 28, bVictoire ? C_OR : C_ROUGE);
        DrawText(sSub, (WIN_LARGEUR - MeasureText(sSub, 18)) / 2, 144, 18, C_BLANC);
    }

    fDessinerPanneau((Rectangle){170, 225, 940, 360}, C_PANNEAU, C_BORDURE, 1.5f);
    DrawText("BILAN FINAL DE L'ECURIE RADIATOR SPRINGS :", 205, 248, 18, C_BLEU);

    for (i = 0; i < NB_COUREURS; i++) {
        const Coureur *c = &pEtat->coureurs[i];
        int y = 290 + i * 56;
        fDessinerPanneau((Rectangle){205, (float)y, 870, 46}, C_CARTE, fCouleurPilote(c->iNumero), 1.5f);
        fDessinerVoiture(220, (float)(y + 10), fCouleurPilote(c->iNumero), !c->bAbandonne);
        DrawText(TextFormat("P%02d / 43   |   %-20s #%02d   |   Pneus: %3d%%   |   Carbu: %3d%%   %s",
                            c->iPosition, c->sNom, c->iNumero,
                            100 - c->iUsure, c->iCarburant,
                            c->bAbandonne ? "[ABANDON]" : ""),
                 305, y + 14, 16, c->bAbandonne ? C_ROUGE : C_BLANC);
    }

    DrawText(bVictoire ? "Doc Hudson : \"Ka-Chow ! Vous avez dirige l'ecurie comme un vrai champion de la Piston Cup !\""
                       : "Doc Hudson : \"Une course difficile forge les champions. Revenez plus forts au prochain depart !\"",
             210, 534, 15, C_OR);

    if (fBouton((Rectangle){360, 620, 260, 54}, "REJOUER UNE COURSE", C_VERT_FONCE, C_VERT, C_BLANC, 18, 1)) {
        fLibererCourse(g_app.pEtat);
        g_app.pEtat = NULL;
        g_app.ecran = ECRAN_ACCUEIL;
    }
    if (fBouton((Rectangle){660, 620, 260, 54}, "QUITTER LE JEU", C_ROUGE_FONCE, C_ROUGE, C_BLANC, 18, 1)) {
        g_app.bQuitterDemande = 1;
    }
}

/* ===== Point d'entree GUI Raylib ===== */

int fLancerGUI(void)
{
    memset(&g_app, 0, sizeof(AppRaylib));
    g_app.ecran       = ECRAN_ACCUEIL;
    g_app.modal       = MODAL_AUCUN;
    g_app.iPiloteSel  = -1;
    g_app.iSoutienSel = -1;
    g_app.approcheSel = APPROCHE_EQUILIBRE;

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(WIN_LARGEUR, WIN_HAUTEUR, "Piston Cup - Live Racing Broadcast | Doc Hudson Pit Wall");
    SetTargetFPS(60);

    while (!WindowShouldClose() && !g_app.bQuitterDemande) {
        float dt = GetFrameTime();
        g_app.fTempsCourse += dt;
        if (g_app.fFlashTimer > 0.0f)     g_app.fFlashTimer -= dt;
        if (g_app.fTransitionTour > 0.0f) g_app.fTransitionTour -= dt;

        BeginDrawing();
        ClearBackground(C_NOIR);

        if (g_app.ecran == ECRAN_ACCUEIL)      fRenduAccueil();
        else if (g_app.ecran == ECRAN_COURSE)  fRenduCourse();
        else if (g_app.ecran == ECRAN_FIN)     fRenduFin();

        fRenduModals();

        EndDrawing();
    }

    if (g_app.pEtat != NULL) {
        fLibererCourse(g_app.pEtat);
        g_app.pEtat = NULL;
    }
    fFermerLogger();
    CloseWindow();

    return 0;
}
