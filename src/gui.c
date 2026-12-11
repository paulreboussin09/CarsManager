/**
 * @file gui.c
 * @brief Interface graphique Piston Cup, version A "Paddock" (Raylib).
 *
 * Inspiration directe d'un tableau de bord de directeur d'ecurie :
 *  - Entete avec titre de page et grand bouton d'action en haut a droite
 *  - Carte ecurie + classement a gauche
 *  - 4 cartes pilotes (rang, nom, voiture, stats, jauges) au centre
 *  - Carte "Preparation de l'intervention" (circuit, enjeux, choix)
 *  - Colonne "Radio et evenements" a droite
 *  - Barre de navigation basse a onglets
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
#include <ctype.h>

/* ===== Dimensions ===== */
#define WIN_LARGEUR  1280
#define WIN_HAUTEUR   780
#define TITRE_FENETRE "Piston Cup - Paddock"

/* ===== Palette "Paddock" ===== */
#define C_FOND_HAUT     (Color){ 16,  36,  44, 255}
#define C_FOND_BAS      (Color){  6,  13,  17, 255}
#define C_PANNEAU       (Color){ 17,  33,  41, 240}
#define C_PANNEAU_HAUT  (Color){ 25,  47,  57, 255}
#define C_PANNEAU_SURV  (Color){ 33,  60,  72, 255}
#define C_LIGNE         (Color){ 44,  72,  84, 255}
#define C_LIGNE_DOUCE   (Color){ 29,  52,  62, 255}
#define C_TEXTE         (Color){236, 242, 244, 255}
#define C_TEXTE_DOUX    (Color){134, 158, 168, 255}
#define C_CYAN          (Color){  0, 210, 190, 255}
#define C_ROUGE         (Color){225,  32,  48, 255}
#define C_VERT          (Color){ 52, 199, 118, 255}
#define C_ORANGE        (Color){245, 150,  40, 255}
#define C_JAUNE         (Color){247, 200,  60, 255}
#define C_NOIR          (Color){  5,  10,  13, 255}
#define C_BLEU          (Color){ 48, 116, 232, 255}
#define C_VIOLET        (Color){150, 110, 230, 255}

#define COL_RADIO_NEUTRE  C_CYAN
#define COL_RADIO_SUCCES  C_VERT
#define COL_RADIO_PARTIEL C_JAUNE
#define COL_RADIO_ECHEC   C_ROUGE

/* ===== Polices : DIN-like pour les titres, sans-serif pour le texte ===== */
static const char *s_aCheminsTexte[] = {
    "C:/Windows/Fonts/segoeui.ttf",
    "/System/Library/Fonts/Supplemental/Arial.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
};
static const char *s_aCheminsGras[] = {
    "C:/Windows/Fonts/segoeuib.ttf",
    "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
};
static const char *s_aCheminsTitre[] = {
    "C:/Windows/Fonts/bahnschrift.ttf",
    "/System/Library/Fonts/Supplemental/DIN Alternate Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
};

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

    int              bCurseurMain;
} AppRaylib;

static AppRaylib g_app;

/* ===== Polices ===== */
static Font g_policeTexte;
static Font g_policeGras;
static Font g_policeTitre;
static int  g_bPoliceTexteTTF;
static int  g_bPoliceGrasTTF;
static int  g_bPoliceTitreTTF;

#define NB_ELEMENTS(tab) ((int)(sizeof(tab) / sizeof((tab)[0])))

static int fChargerPolice(const char *aChemins[], int iNbChemins, int iTaille, Font *pPolice)
{
    int aCodepoints[200];
    int iNbCodepoints = 0;
    int i;

    for (i = 32; i <= 126; i++)  aCodepoints[iNbCodepoints++] = i;
    for (i = 160; i <= 255; i++) aCodepoints[iNbCodepoints++] = i;
    aCodepoints[iNbCodepoints++] = 0x2019; /* apostrophe typographique */
    aCodepoints[iNbCodepoints++] = 0x2212; /* signe moins              */

    for (i = 0; i < iNbChemins; i++) {
        if (FileExists(aChemins[i])) {
            Font police = LoadFontEx(aChemins[i], iTaille, aCodepoints, iNbCodepoints);
            if (police.texture.id != 0 && police.glyphCount > 0) {
                GenTextureMipmaps(&police.texture);
                SetTextureFilter(police.texture, TEXTURE_FILTER_TRILINEAR);
                *pPolice = police;
                return 1;
            }
        }
    }
    *pPolice = GetFontDefault();
    return 0;
}

static void fChargerPolices(void)
{
    g_bPoliceTexteTTF = fChargerPolice(s_aCheminsTexte, NB_ELEMENTS(s_aCheminsTexte), 48, &g_policeTexte);
    g_bPoliceGrasTTF  = fChargerPolice(s_aCheminsGras,  NB_ELEMENTS(s_aCheminsGras),  48, &g_policeGras);
    g_bPoliceTitreTTF = fChargerPolice(s_aCheminsTitre, NB_ELEMENTS(s_aCheminsTitre), 96, &g_policeTitre);
}

static void fLibererPolices(void)
{
    if (g_bPoliceTexteTTF) UnloadFont(g_policeTexte);
    if (g_bPoliceGrasTTF)  UnloadFont(g_policeGras);
    if (g_bPoliceTitreTTF) UnloadFont(g_policeTitre);
}

/* ===== Helpers texte ===== */

static float fEspacement(Font police, float fTaille)
{
    return (police.texture.id == GetFontDefault().texture.id) ? fTaille / 10.0f : 0.0f;
}

static void fTexte(Font police, const char *sTexte, float x, float y, float fTaille, Color col)
{
    DrawTextEx(police, sTexte, (Vector2){ floorf(x), floorf(y) }, fTaille, fEspacement(police, fTaille), col);
}

static float fLargeurTexte(Font police, const char *sTexte, float fTaille)
{
    return MeasureTextEx(police, sTexte, fTaille, fEspacement(police, fTaille)).x;
}

static void fTexteDroite(Font police, const char *sTexte, float xDroite, float y, float fTaille, Color col)
{
    fTexte(police, sTexte, xDroite - fLargeurTexte(police, sTexte, fTaille), y, fTaille, col);
}

/* Centre chaque ligne (separees par '\n') dans le rectangle. */
static void fTexteCentre(Font police, const char *sTexte, Rectangle rc, float fTaille, Color col)
{
    char  sLigne[160];
    int   iNbLignes = 1;
    int   i, j;
    float fHautLigne = fTaille * 1.2f;
    float y;

    for (i = 0; sTexte[i] != '\0'; i++) {
        if (sTexte[i] == '\n') iNbLignes++;
    }
    y = rc.y + (rc.height - (iNbLignes * fHautLigne - fTaille * 0.2f)) * 0.5f;

    i = 0;
    while (1) {
        j = 0;
        while (sTexte[i] != '\0' && sTexte[i] != '\n' && j < (int)sizeof(sLigne) - 1) {
            sLigne[j++] = sTexte[i++];
        }
        sLigne[j] = '\0';
        fTexte(police, sLigne,
               rc.x + (rc.width - fLargeurTexte(police, sLigne, fTaille)) * 0.5f,
               y, fTaille, col);
        y += fHautLigne;
        if (sTexte[i] == '\0') break;
        i++;
    }
}

/* Texte avec retour a la ligne automatique. Retourne la hauteur utilisee. */
static float fTexteMultiligne(Font police, const char *sTexte, float x, float y,
                              float fLargeurMax, float fTaille, float fInterligne, Color col)
{
    char  sLigne[256];
    char  sEssai[256];
    char  sMot[128];
    int   iLen = 0;
    int   i    = 0;
    float yDep = y;

    sLigne[0] = '\0';
    while (1) {
        int k = 0;

        while (sTexte[i] == ' ') i++;

        if (sTexte[i] == '\n' || sTexte[i] == '\0') {
            if (iLen > 0) {
                fTexte(police, sLigne, x, y, fTaille, col);
                y += fInterligne;
            }
            iLen = 0;
            sLigne[0] = '\0';
            if (sTexte[i] == '\0') break;
            i++;
            continue;
        }

        while (sTexte[i] != ' ' && sTexte[i] != '\n' && sTexte[i] != '\0' && k < (int)sizeof(sMot) - 1) {
            sMot[k++] = sTexte[i++];
        }
        sMot[k] = '\0';

        if (iLen == 0) snprintf(sEssai, sizeof(sEssai), "%s", sMot);
        else           snprintf(sEssai, sizeof(sEssai), "%s %s", sLigne, sMot);

        if (iLen > 0 && fLargeurTexte(police, sEssai, fTaille) > fLargeurMax) {
            fTexte(police, sLigne, x, y, fTaille, col);
            y += fInterligne;
            snprintf(sLigne, sizeof(sLigne), "%s", sMot);
        } else {
            snprintf(sLigne, sizeof(sLigne), "%s", sEssai);
        }
        iLen = (int)strlen(sLigne);
    }
    return y - yDep;
}

/* "Flash McQueen" -> "Flash" / "McQueen" */
static void fSeparerNom(const char *sNom, char *sPrenom, char *sNomFamille, int iTaille)
{
    int i = 0, j = 0;

    while (sNom[i] != '\0' && sNom[i] != ' ' && i < iTaille - 1) {
        sPrenom[i] = sNom[i];
        i++;
    }
    sPrenom[i] = '\0';

    if (sNom[i] == ' ') {
        i++;
        while (sNom[i] != '\0' && j < iTaille - 1) {
            sNomFamille[j++] = sNom[i++];
        }
        sNomFamille[j] = '\0';
    } else {
        fCopyString(sNomFamille, sPrenom);
        sPrenom[0] = '\0';
    }
}

/* Survol d'une zone cliquable (ignore le fond quand un modal est ouvert). */
static int fSurvol(Rectangle rc, int bEnabled, int bDansModal)
{
    int bHover = (bEnabled && (bDansModal || g_app.modal == MODAL_AUCUN) &&
                  CheckCollisionPointRec(GetMousePosition(), rc));
    if (bHover) g_app.bCurseurMain = 1;
    return bHover;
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
    g_app.colRadioDoc     = COL_RADIO_NEUTRE;
    fCopyString(g_app.sRadioDoc,
        "\"Ici Doc Hudson au muret des stands. Les moteurs rugissent, gardez un oeil sur les pneus et choisissez le bon pilote !\"");
    fCopyString(g_app.sCommentaireDoc,
        "Cliquez sur une carte pilote pour le selectionner.");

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
        g_app.colRadioDoc = COL_RADIO_ECHEC;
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
            g_app.colRadioDoc = COL_RADIO_SUCCES;
        } else if (iRes == RESULTAT_PARTIEL) {
            sprintf(g_app.sRadioDoc,
                    "\"Bien rattrape %s, tu limites la casse en P%02d/43. On garde le cap.\"",
                    c->sNom, c->iPosition);
            fCopyString(g_app.sCommentaireDoc, "Resultat neutre : aucune place perdue.");
            g_app.colRadioDoc = COL_RADIO_PARTIEL;
        } else {
            sprintf(g_app.sRadioDoc,
                    "\"Alerte radio ! %s est en difficulte sur '%s' -> P%02d/43 (%s) !\"",
                    c->sNom, fNomTypeEvenement(pEvt->type), c->iPosition,
                    c->bAbandonne ? "ABANDON" : fNomEtatMental(c->etatMental));
            fCopyString(g_app.sCommentaireDoc,
                c->bAbandonne ? "Voiture hors course !" : "Un passage aux stands calmera son etat mental.");
            g_app.colRadioDoc = COL_RADIO_ECHEC;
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

/* Reprise de la derniere sauvegarde (meme logique que l'original). */
static void fReprendreSauvegarde(void)
{
    fInitLogger();
    g_app.pEtat = fInitialiserCourse(DIFFICULTE_PRO);
    if (g_app.pEtat != NULL && fChargerPartie(g_app.pEtat, CHEMIN_SAVE_BIN)) {
        g_app.ecran = ECRAN_COURSE;
        fSauverPositionsPrecedentes(g_app.pEtat);
        fCopyString(g_app.sRadioDoc, "\"Sauvegarde chargee. Tout le monde en piste !\"");
        fCopyString(g_app.sCommentaireDoc, "Reprise de la course en direct.");
        g_app.colRadioDoc = COL_RADIO_SUCCES;
    } else {
        if (g_app.pEtat != NULL) {
            fLibererCourse(g_app.pEtat);
            g_app.pEtat = NULL;
        }
    }
}

/* Gestion molette sur le classement (meme logique que l'original). */
static void fGererMolettePeloton(void)
{
    if (g_app.modal == MODAL_AUCUN) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            g_app.iScrollPeloton -= (int)(wheel * 3.0f);
            if (g_app.iScrollPeloton < 0) g_app.iScrollPeloton = 0;
            if (g_app.iScrollPeloton > 25) g_app.iScrollPeloton = 25;
        }
    }
}

static void fDefilerPeloton(int iPas)
{
    g_app.iScrollPeloton += iPas;
    if (g_app.iScrollPeloton < 0) g_app.iScrollPeloton = 0;
    if (g_app.iScrollPeloton > 25) g_app.iScrollPeloton = 25;
}

/* Clic sur une carte pilote (meme logique que l'original). */
static int fGererClicPilote(Rectangle rcCarte, int i)
{
    const Coureur *c = &g_app.pEtat->coureurs[i];
    int bDispo = (c->bDisponible && !c->bAbandonne);
    int bHover = fSurvol(rcCarte, bDispo, 0);

    if (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        g_app.iPiloteSel  = i;
        g_app.iSoutienSel = -1;
    }
    return bHover;
}

/* Affinite duo affichee (meme regle que l'original). */
static const char *fTexteAffinite(int iNumPrinc, int iNumSoutien, int *pType)
{
    if ((iNumPrinc == 95 && iNumSoutien == 51) || (iNumPrinc == 51 && iNumSoutien == 95)) {
        *pType = 1;
        return "+3 synergie";
    }
    if ((iNumPrinc == 95 && iNumSoutien == 27) || (iNumPrinc == 27 && iNumSoutien == 95)) {
        *pType = -1;
        return "-2 clash d'ego";
    }
    *pType = 0;
    return "+1 soutien";
}

static int fNbPilotesDispo(const EtatCourse *pEtat)
{
    int i, iNb = 0;
    for (i = 0; i < NB_COUREURS; i++) {
        if (pEtat->coureurs[i].bDisponible && !pEtat->coureurs[i].bAbandonne) iNb++;
    }
    return iNb;
}

static const Evenement *fEvenementCourant(const EtatCourse *pEtat)
{
    return (pEtat->iIdxEvtActuel < pEtat->pListeEvts->iNb)
           ? &pEtat->pListeEvts->pEvenements[pEtat->iIdxEvtActuel] : NULL;
}

static int fStatParCle(const Coureur *c, int k)
{
    switch (k) {
        case 0:  return c->stats.iVitesse;
        case 1:  return c->stats.iEndurance;
        case 2:  return c->stats.iTechnique;
        default: return c->stats.iMental;
    }
}

static const char *s_aClesStats[4] = {"vitesse", "endurance", "technique", "mental"};

/* ===== Prototypes du rendu (propres a chaque version) ===== */
static void fChargerDecor(void);
static void fLibererDecor(void);
static void fDessinerFond(void);
static void fRenduAccueil(void);
static void fRenduCourse(void);
static void fRenduModals(void);
static void fRenduFin(void);

/* ========================================================================== */
/* ===== Rendu version A "Paddock" ===== */
/* ========================================================================== */

/* ===== Grille de mise en page (multiples de 8) ===== */
#define MARGE        16
#define ESPACE        8
#define RAYON         3.0f
#define Y_CONTENU    80
#define Y_NAV       716
#define H_PIED       28
#define H_LIGNE_CLAS 20

/* Colonnes de l'ecran de course */
#define X_GAUCHE     16
#define W_GAUCHE    300
#define X_CENTRE    328
#define W_CENTRE    600
#define X_DROITE    940
#define W_DROITE    324

/* ===== Decor ===== */
static Texture2D g_texHalo;
static int       g_bHaloCharge;

/* ===== Styles de boutons ===== */
typedef enum {
    BTN_PRIMAIRE = 0,
    BTN_SECONDAIRE,
    BTN_DANGER
} StyleBouton;

/* ===== Helpers de dessin ===== */

static Color fCouleurPilote(int iNumero)
{
    switch (iNumero) {
        case 95: return C_ROUGE;   /* Flash McQueen       */
        case 44: return C_CYAN;    /* Lewis Hamilton      */
        case 27: return C_BLEU;    /* Francesco Bernoulli */
        case 51: return C_JAUNE;   /* Cruz Ramirez        */
        default: return C_TEXTE_DOUX;
    }
}

static void fRectArrondi(Rectangle rc, float fRayon, Color col)
{
    float fMin = (rc.width < rc.height) ? rc.width : rc.height;
    if (fMin <= 0.0f) return;
    DrawRectangleRounded(rc, (2.0f * fRayon) / fMin, 4, col);
}

static void fContour(Rectangle rc, float fEpaisseur, Color col)
{
    DrawRectangleLinesEx(rc, fEpaisseur, col);
}

/* Triangle dessine dans les deux sens (insensible a l'ordre des sommets). */
static void fTriangle(Vector2 a, Vector2 b, Vector2 c, Color col)
{
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);
}

static void fQuad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col)
{
    fTriangle(a, b, c, col);
    fTriangle(a, c, d, col);
}

/* Petit chevron de variation de position (haut = gain). */
static void fCaret(float x, float y, int bHaut, Color col)
{
    if (bHaut) fTriangle((Vector2){x, y - 4}, (Vector2){x - 4, y + 3}, (Vector2){x + 4, y + 3}, col);
    else       fTriangle((Vector2){x, y + 4}, (Vector2){x - 4, y - 3}, (Vector2){x + 4, y - 3}, col);
}

/* Variation de position : chevron + valeur. Retourne la largeur dessinee. */
static float fDelta(float x, float y, int iDelta, float fTaille)
{
    char  sBuf[16];
    Color col;
    if (iDelta == 0) return 0.0f;
    col = (iDelta > 0) ? C_VERT : C_ROUGE;
    snprintf(sBuf, sizeof(sBuf), "%d", (iDelta > 0) ? iDelta : -iDelta);
    fCaret(x + 4, y + fTaille * 0.55f, iDelta > 0, col);
    fTexte(g_policeGras, sBuf, x + 11, y, fTaille, col);
    return 11 + fLargeurTexte(g_policeGras, sBuf, fTaille);
}

/* Libelle de section : petites capitales grises + filet. */
static void fEnteteSection(float x, float y, float w, const char *sLabel)
{
    float fL = fLargeurTexte(g_policeGras, sLabel, 11);
    fTexte(g_policeGras, sLabel, x, y, 11, C_TEXTE_DOUX);
    DrawRectangle((int)(x + fL + 8), (int)(y + 6), (int)(w - fL - 8), 1, C_LIGNE_DOUCE);
}

/* Panneau translucide avec titre et pied de page facultatifs. */
static void fPanneau(Rectangle rc, const char *sTitre, const char *sPied)
{
    fRectArrondi(rc, RAYON, C_PANNEAU);
    fContour(rc, 1.0f, C_LIGNE_DOUCE);
    if (sTitre != NULL) {
        fTexte(g_policeGras, sTitre, rc.x + 12, rc.y + 12, 15, C_TEXTE);
    }
    if (sPied != NULL) {
        float yPied = rc.y + rc.height - H_PIED;
        DrawRectangle((int)rc.x + 1, (int)yPied, (int)rc.width - 2, 1, C_LIGNE_DOUCE);
        fTexte(g_policeTexte, sPied, rc.x + 12, yPied + 8, 12, C_TEXTE_DOUX);
    }
}

/* Bouton standard. Retourne 1 si clique. */
static int fBouton(Rectangle rc, const char *sLabel, StyleBouton style,
                   int bActif, int bDansModal)
{
    int   bHover = fSurvol(rc, bActif, bDansModal);
    Color cFond, cTexte, cBord;

    if (!bActif) {
        cFond  = C_PANNEAU_HAUT;
        cTexte = C_TEXTE_DOUX;
        cBord  = C_LIGNE_DOUCE;
    } else if (style == BTN_PRIMAIRE) {
        cFond  = bHover ? (Color){60, 230, 212, 255} : C_CYAN;
        cTexte = C_NOIR;
        cBord  = cFond;
    } else if (style == BTN_DANGER) {
        cFond  = bHover ? (Color){245, 60, 74, 255} : C_ROUGE;
        cTexte = C_TEXTE;
        cBord  = cFond;
    } else {
        cFond  = bHover ? C_PANNEAU_SURV : C_PANNEAU_HAUT;
        cTexte = C_TEXTE;
        cBord  = bHover ? C_TEXTE_DOUX : C_LIGNE;
    }

    fRectArrondi(rc, RAYON, cFond);
    fContour(rc, 1.0f, cBord);
    fTexteCentre(g_policeGras, sLabel, rc, 13, cTexte);

    return (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}

/* Bouton de choix (bascule) sur deux lignes : libelle + sous-texte colore. */
static int fBoutonChoix(Rectangle rc, const char *sLabel, const char *sSous,
                        Color colSous, int bSel)
{
    int   bHover = fSurvol(rc, 1, 0);
    Color cFond  = bSel ? (Color){0, 210, 190, 34} : (bHover ? C_PANNEAU_SURV : C_PANNEAU_HAUT);
    Color cBord  = bSel ? C_CYAN : (bHover ? C_TEXTE_DOUX : C_LIGNE);
    float fLargMax = rc.width - 20;

    fRectArrondi(rc, RAYON, cFond);
    fContour(rc, 1.0f, cBord);
    if (bSel) DrawRectangle((int)rc.x, (int)rc.y, 3, (int)rc.height, C_CYAN);

    fTexte(g_policeGras, sLabel, rc.x + 12, rc.y + 5, 13, C_TEXTE);
    if (sSous != NULL && fLargeurTexte(g_policeTexte, sSous, 11) <= fLargMax) {
        fTexte(g_policeTexte, sSous, rc.x + 12, rc.y + 21, 11, colSous);
    }
    return (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}

/* Petit bouton icone fleche (defilement du classement). */
static int fBoutonFleche(Rectangle rc, int bHaut, int bActif)
{
    int   bHover = fSurvol(rc, bActif, 0);
    Color cIcone = bActif ? (bHover ? C_TEXTE : C_TEXTE_DOUX) : C_LIGNE;

    fRectArrondi(rc, RAYON, bHover ? C_PANNEAU_SURV : C_PANNEAU_HAUT);
    fContour(rc, 1.0f, C_LIGNE_DOUCE);
    fCaret(rc.x + rc.width * 0.5f, rc.y + rc.height * 0.5f, bHaut, cIcone);
    return (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}

/* Pastille de statut (DISPO, MISSION, ABANDON...). */
static void fPastille(float xDroite, float y, const char *sTexte, Color col)
{
    float     w  = fLargeurTexte(g_policeGras, sTexte, 10) + 12;
    Rectangle rc = {xDroite - w, y, w, 16};
    fRectArrondi(rc, 2.0f, Fade(col, 0.18f));
    fTexteCentre(g_policeGras, sTexte, rc, 10, col);
}

/* Jauge fine (pneus / carburant). */
static void fJauge(float x, float y, float w, int iPct)
{
    Color col;
    if (iPct < 0)   iPct = 0;
    if (iPct > 100) iPct = 100;
    col = (iPct >= 60) ? C_VERT : ((iPct >= 30) ? C_ORANGE : C_ROUGE);
    DrawRectangle((int)x, (int)y, (int)w, 3, C_LIGNE_DOUCE);
    DrawRectangle((int)x, (int)y, (int)(w * iPct / 100.0f), 3, col);
}

/* Voiture de stock-car vue de profil (gabarit 120 x 42, echelle fEch). */
static void fDessinerVoiture(float x, float y, float fEch, Color col, int iNumero)
{
    Color cSombre = ColorBrightness(col, -0.45f);
    Color cVitre  = (Color){ 18, 30, 38, 255};
    Color cPneu   = (Color){ 14, 16, 18, 255};
    Color cJante  = (Color){150, 162, 168, 255};
    float s = fEch;
    char  sNum[8];

    /* Ombre au sol */
    DrawEllipse((int)(x + 60 * s), (int)(y + 41 * s), 58 * s, 3.5f * s, Fade(BLACK, 0.45f));

    /* Habitacle (toit) */
    fQuad((Vector2){x + 32 * s, y + 17 * s}, (Vector2){x + 46 * s, y + 4 * s},
          (Vector2){x + 80 * s, y + 4 * s},  (Vector2){x + 98 * s, y + 17 * s}, col);
    /* Vitres */
    fQuad((Vector2){x + 40 * s, y + 16 * s}, (Vector2){x + 49 * s, y + 7.5f * s},
          (Vector2){x + 63 * s, y + 7.5f * s}, (Vector2){x + 63 * s, y + 16 * s}, cVitre);
    fQuad((Vector2){x + 67 * s, y + 16 * s}, (Vector2){x + 67 * s, y + 7.5f * s},
          (Vector2){x + 79 * s, y + 7.5f * s}, (Vector2){x + 89 * s, y + 16 * s}, cVitre);

    /* Caisse */
    DrawRectangleRounded((Rectangle){x + 2 * s, y + 16 * s, 116 * s, 18 * s}, 0.45f, 6, col);
    DrawRectangle((int)(x + 6 * s), (int)(y + 28 * s), (int)(108 * s), (int)(5 * s), cSombre);
    /* Aileron arriere */
    DrawRectangle((int)(x + 1 * s), (int)(y + 12 * s), (int)(14 * s), (int)(3 * s), cSombre);
    /* Phare */
    DrawRectangle((int)(x + 112 * s), (int)(y + 20 * s), (int)(5 * s), (int)(3 * s), (Color){240, 240, 220, 255});

    /* Rond de numero sur la portiere */
    DrawCircle((int)(x + 61 * s), (int)(y + 24 * s), 7.5f * s, (Color){240, 244, 245, 255});
    snprintf(sNum, sizeof(sNum), "%d", iNumero);
    {
        float fT = 9.0f * s;
        float fW = fLargeurTexte(g_policeTitre, sNum, fT);
        fTexte(g_policeTitre, sNum, x + 61 * s - fW * 0.5f, y + 24 * s - fT * 0.5f, fT, C_NOIR);
    }

    /* Roues */
    DrawCircle((int)(x + 27 * s), (int)(y + 33 * s), 9.0f * s, cPneu);
    DrawCircle((int)(x + 27 * s), (int)(y + 33 * s), 5.0f * s, cJante);
    DrawCircle((int)(x + 27 * s), (int)(y + 33 * s), 2.0f * s, cPneu);
    DrawCircle((int)(x + 94 * s), (int)(y + 33 * s), 9.0f * s, cPneu);
    DrawCircle((int)(x + 94 * s), (int)(y + 33 * s), 5.0f * s, cJante);
    DrawCircle((int)(x + 94 * s), (int)(y + 33 * s), 2.0f * s, cPneu);
}

/* "Portrait" pilote : voiture sur fondu aux couleurs de l'equipe. */
static void fDessinerPortrait(Rectangle rc, int iNumero, float fEchVoiture)
{
    Color col = fCouleurPilote(iNumero);
    char  sNum[8];
    float fTailleNum = rc.height * 0.95f;

    DrawRectangleGradientV((int)rc.x, (int)rc.y, (int)rc.width, (int)rc.height,
                           Fade(col, 0.42f), Fade(col, 0.04f));
    snprintf(sNum, sizeof(sNum), "%d", iNumero);
    fTexteDroite(g_policeTitre, sNum, rc.x + rc.width - 6, rc.y + rc.height * 0.02f,
                 fTailleNum, Fade(C_TEXTE, 0.10f));
    fDessinerVoiture(rc.x + (rc.width - 120 * fEchVoiture) * 0.5f,
                     rc.y + rc.height - 46 * fEchVoiture,
                     fEchVoiture, col, iNumero);
}

/* Ovale de piste (segments epais). */
static void fDessinerOvale(float cx, float cy, float rx, float ry, float fEp, Color col)
{
    int i;
    int iNbSeg = 72;
    for (i = 0; i < iNbSeg; i++) {
        float a0 = (float)i / iNbSeg * 2.0f * PI;
        float a1 = (float)(i + 1) / iNbSeg * 2.0f * PI;
        DrawLineEx((Vector2){cx + cosf(a0) * rx, cy + sinf(a0) * ry},
                   (Vector2){cx + cosf(a1) * rx, cy + sinf(a1) * ry}, fEp, col);
    }
}

/* Position sur l'ovale selon le rang (le leader est sur la ligne). */
static Vector2 fPointOvale(float cx, float cy, float rx, float ry, int iPos)
{
    float a = PI * 0.5f - ((float)(iPos - 1) / NB_TOTAL_PILOTES) * 2.0f * PI;
    return (Vector2){cx + cosf(a) * rx, cy + sinf(a) * ry};
}

/* Drapeau de course correspondant au type d'evenement. */
static void fDessinerDrapeau(float x, float y, float w, float h, TypeEvenement type)
{
    int i;
    DrawRectangle((int)x - 2, (int)y, 2, (int)(h * 1.8f), C_TEXTE_DOUX);

    switch (type) {
        case EVT_DRAPEAU_ROUGE:
            DrawRectangle((int)x, (int)y, (int)w, (int)h, C_ROUGE);
            break;
        case EVT_ACCROCHAGE: /* drapeau noir et blanc : avertissement */
            fTriangle((Vector2){x, y}, (Vector2){x + w, y}, (Vector2){x, y + h}, C_TEXTE);
            fTriangle((Vector2){x + w, y}, (Vector2){x + w, y + h}, (Vector2){x, y + h}, C_NOIR);
            break;
        case EVT_MECANIQUE: /* drapeau noir a disque orange */
            DrawRectangle((int)x, (int)y, (int)w, (int)h, C_NOIR);
            DrawCircle((int)(x + w * 0.5f), (int)(y + h * 0.5f), h * 0.3f, C_ORANGE);
            break;
        case EVT_METEO: /* rayures rouges et jaunes : piste glissante */
            for (i = 0; i < 6; i++) {
                DrawRectangle((int)(x + i * w / 6.0f), (int)y, (int)(w / 6.0f + 1), (int)h,
                              (i % 2 == 0) ? C_JAUNE : C_ROUGE);
            }
            break;
        case EVT_DEPASSEMENT:
            DrawRectangle((int)x, (int)y, (int)w, (int)h, C_VERT);
            break;
        case EVT_STRATEGIE:
            DrawRectangle((int)x, (int)y, (int)w, (int)h, C_BLEU);
            break;
        default: /* arrets aux stands : drapeau jaune */
            DrawRectangle((int)x, (int)y, (int)w, (int)h, C_JAUNE);
            break;
    }
    if (type != EVT_ACCROCHAGE) DrawRectangleLines((int)x, (int)y, (int)w, (int)h, Fade(C_NOIR, 0.4f));
}

/* Couleur d'accent d'un type d'evenement. */
static Color fCouleurEvenement(TypeEvenement type)
{
    switch (type) {
        case EVT_DRAPEAU_ROUGE:
        case EVT_ACCROCHAGE:
        case EVT_MECANIQUE:   return C_ROUGE;
        case EVT_METEO:       return C_BLEU;
        case EVT_DEPASSEMENT: return C_VERT;
        case EVT_STRATEGIE:   return C_VIOLET;
        default:              return C_JAUNE;
    }
}

/* Motif de rayures diagonales dans un rectangle (decoupe par scissor). */
static void fRayures(Rectangle rc, Color col)
{
    float x;
    BeginScissorMode((int)rc.x, (int)rc.y, (int)rc.width, (int)rc.height);
    for (x = rc.x - rc.height; x < rc.x + rc.width; x += 10.0f) {
        DrawLineEx((Vector2){x, rc.y + rc.height}, (Vector2){x + rc.height, rc.y}, 3.0f, col);
    }
    EndScissorMode();
}

/* Fleche "continuer" du bouton d'action. */
static void fFleche(float x, float y, Color col)
{
    DrawRectangle((int)x - 10, (int)y - 1, 12, 3, col);
    fTriangle((Vector2){x + 8, y + 0.5f}, (Vector2){x + 1, y - 6}, (Vector2){x + 1, y + 7}, col);
}

/* Bloc chiffre-cle d'entete : petit libelle + valeur DIN. */
static void fChiffreCle(float x, float y, const char *sLabel, const char *sValeur, Color colValeur)
{
    fTexte(g_policeGras, sLabel, x, y, 10, C_TEXTE_DOUX);
    fTexte(g_policeTitre, sValeur, x, y + 14, 26, colValeur);
}

/* Ligne d'un tableau "libelle | valeur" avec filet. */
static void fLigneTableau(float x, float y, float w, const char *sLabel, const char *sValeur, Color colValeur)
{
    fTexte(g_policeTexte, sLabel, x, y + 3, 12, C_TEXTE_DOUX);
    fTexteDroite(g_policeGras, sValeur, x + w, y + 3, 12, colValeur);
    DrawRectangle((int)x, (int)(y + 20), (int)w, 1, C_LIGNE_DOUCE);
}

/* ===== Decor et fond ===== */

static void fChargerDecor(void)
{
    Image img = GenImageGradientRadial(256, 256, 0.0f, (Color){0, 210, 190, 255}, (Color){0, 210, 190, 0});
    g_texHalo = LoadTextureFromImage(img);
    UnloadImage(img);
    g_bHaloCharge = (g_texHalo.id != 0);
    if (g_bHaloCharge) SetTextureFilter(g_texHalo, TEXTURE_FILTER_BILINEAR);
}

static void fLibererDecor(void)
{
    if (g_bHaloCharge) UnloadTexture(g_texHalo);
    g_bHaloCharge = 0;
}

static void fHalo(float cx, float cy, float fRayon, float fAlpha)
{
    if (!g_bHaloCharge) return;
    DrawTexturePro(g_texHalo, (Rectangle){0, 0, 256, 256},
                   (Rectangle){cx - fRayon, cy - fRayon, 2 * fRayon, 2 * fRayon},
                   (Vector2){0, 0}, 0.0f, Fade(WHITE, fAlpha));
}

/* Fond sombre "flou" : degrade vertical + deux halos tres discrets. */
static void fDessinerFond(void)
{
    ClearBackground(C_FOND_BAS);
    DrawRectangleGradientV(0, 0, WIN_LARGEUR, WIN_HAUTEUR, C_FOND_HAUT, C_FOND_BAS);
    fHalo(260.0f, 120.0f, 520.0f, 0.07f);
    fHalo(1120.0f, 640.0f, 460.0f, 0.05f);
}

/* ===== Barre de navigation basse ===== */

typedef struct {
    const char *sLabel;
    int         iIcone;
} OngletNav;

/* Icones vectorielles simples (16 x 16). */
static void fIconeNav(int iIcone, float x, float y, Color col)
{
    int i, j;
    switch (iIcone) {
        case 0: /* damier */
            for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) {
                if ((i + j) % 2 == 0) DrawRectangle((int)x + i * 4, (int)y + j * 4, 4, 4, col);
            }
            DrawRectangleLines((int)x, (int)y, 16, 16, col);
            break;
        case 1: /* barres */
            DrawRectangle((int)x + 1,  (int)y + 8, 3, 8, col);
            DrawRectangle((int)x + 6,  (int)y + 3, 3, 13, col);
            DrawRectangle((int)x + 11, (int)y + 6, 3, 10, col);
            break;
        case 2: /* liste */
            for (i = 0; i < 4; i++) {
                DrawRectangle((int)x, (int)y + 1 + i * 4, 3, 2, col);
                DrawRectangle((int)x + 5, (int)y + 1 + i * 4, 11, 2, col);
            }
            break;
        case 3: /* pause */
            DrawRectangle((int)x + 3, (int)y + 1, 4, 14, col);
            DrawRectangle((int)x + 10, (int)y + 1, 4, 14, col);
            break;
        default: /* sortie */
            DrawRectangleLines((int)x, (int)y, 10, 16, col);
            DrawRectangle((int)x + 6, (int)y + 7, 9, 2, col);
            fTriangle((Vector2){x + 17, y + 8}, (Vector2){x + 12, y + 4}, (Vector2){x + 12, y + 12}, col);
            break;
    }
}

/* Dessine la barre et retourne l'index de l'onglet clique (-1 sinon). */
static int fBarreNavigation(const OngletNav *aOnglets, int iNb, int iActif, const char *sStatut)
{
    int   i;
    int   iClic = -1;
    float x     = MARGE;

    DrawRectangle(0, Y_NAV, WIN_LARGEUR, WIN_HAUTEUR - Y_NAV, (Color){8, 17, 22, 245});
    DrawRectangle(0, Y_NAV, WIN_LARGEUR, 1, C_LIGNE_DOUCE);

    for (i = 0; i < iNb; i++) {
        float     fL     = fLargeurTexte(g_policeGras, aOnglets[i].sLabel, 13);
        Rectangle rc     = {x, (float)Y_NAV + 1, fL + 56, (float)(WIN_HAUTEUR - Y_NAV - 1)};
        int       bActif = (i == iActif);
        int       bHover = (!bActif && fSurvol(rc, 1, 0));
        Color     col    = bActif ? C_TEXTE : (bHover ? C_TEXTE : C_TEXTE_DOUX);

        if (bActif) {
            DrawRectangle((int)rc.x, (int)rc.y, (int)rc.width, (int)rc.height, Fade(C_ROUGE, 0.10f));
            DrawRectangle((int)rc.x, (int)rc.y, (int)rc.width, 3, C_ROUGE);
        } else if (bHover) {
            DrawRectangle((int)rc.x, (int)rc.y, (int)rc.width, (int)rc.height, Fade(C_TEXTE, 0.04f));
        }
        fIconeNav(aOnglets[i].iIcone, rc.x + 16, rc.y + rc.height * 0.5f - 8, bActif ? C_ROUGE : col);
        fTexte(g_policeGras, aOnglets[i].sLabel, rc.x + 42, rc.y + rc.height * 0.5f - 8, 13, col);
        DrawRectangle((int)(rc.x + rc.width), Y_NAV + 18, 1, WIN_HAUTEUR - Y_NAV - 36, C_LIGNE_DOUCE);

        if (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) iClic = i;
        x += rc.width + 1;
    }

    if (sStatut != NULL) {
        fTexteDroite(g_policeTexte, sStatut, WIN_LARGEUR - MARGE, Y_NAV + 24, 12, C_TEXTE_DOUX);
    }
    return iClic;
}

/* Entete de page : grand titre + sous-titre. */
static void fEntetePage(const char *sTitre, const char *sSousTitre)
{
    fTexte(g_policeTitre, sTitre, MARGE, 12, 40, C_TEXTE);
    fTexte(g_policeTexte, sSousTitre, MARGE + 2, 54, 12, C_TEXTE_DOUX);
}

/* Grand bouton d'appel a l'action en haut a droite (style "Continuer"). */
static int fBoutonAction(Rectangle rc, const char *sTitre, const char *sSous,
                         StyleBouton style, int bActif)
{
    int       bHover = fSurvol(rc, bActif, 0);
    Color     cFond, cTexte, cSous, cRayure;
    Rectangle rcRay  = {rc.x + rc.width - 92, rc.y, 92, rc.height};

    if (!bActif) {
        cFond = C_PANNEAU_HAUT; cTexte = C_TEXTE_DOUX; cSous = C_TEXTE_DOUX;
        cRayure = Fade(C_TEXTE_DOUX, 0.10f);
    } else if (style == BTN_DANGER) {
        cFond = bHover ? (Color){240, 52, 66, 255} : C_ROUGE;
        cTexte = C_TEXTE; cSous = Fade(C_TEXTE, 0.8f);
        cRayure = Fade(BLACK, 0.16f);
    } else {
        cFond = bHover ? (Color){50, 228, 210, 255} : C_CYAN;
        cTexte = C_NOIR; cSous = Fade(C_NOIR, 0.7f);
        cRayure = Fade(BLACK, 0.12f);
    }

    fRectArrondi(rc, RAYON, cFond);
    if (!bActif) fContour(rc, 1.0f, C_LIGNE);
    fRayures(rcRay, cRayure);
    fTexte(g_policeTitre, sTitre, rc.x + 16, rc.y + 9, 24, cTexte);
    fTexte(g_policeTexte, sSous, rc.x + 16, rc.y + 36, 12, cSous);
    if (bActif) fFleche(rc.x + rc.width - 34, rc.y + rc.height * 0.5f, cTexte);

    return (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}

/* ========================================================================== */
/* ===== Ecran 1 : Accueil ===== */
/* ========================================================================== */

typedef struct {
    const char      *sNom;
    const char      *sDetail;
    const char      *sDepart;
    NiveauDifficulte niveau;
    int              iNiveau;
} EntreeMenu;

static const EntreeMenu s_aMenuCategories[3] = {
    {"Rookie", "5 tours  -  malus x0.7",  "Depart P5 - P15",  DIFFICULTE_ROOKIE, 1},
    {"Pro",    "10 tours  -  malus x1.0", "Depart P12 - P28", DIFFICULTE_PRO,    2},
    {"Legend", "12 tours  -  malus x1.5", "Depart P25 - P41", DIFFICULTE_LEGEND, 3}
};

/* Entree de menu principal. Retourne 1 si cliquee. */
static int fEntreeMenu(Rectangle rc, const char *sTitre, const char *sDetail,
                       const char *sDroite, int iNiveau)
{
    int bHover = fSurvol(rc, 1, 0);
    int i;

    fRectArrondi(rc, RAYON, bHover ? C_PANNEAU_SURV : C_PANNEAU);
    fContour(rc, 1.0f, bHover ? C_CYAN : C_LIGNE_DOUCE);
    if (bHover) DrawRectangle((int)rc.x, (int)rc.y, 3, (int)rc.height, C_CYAN);

    fTexte(g_policeTitre, sTitre, rc.x + 20, rc.y + 12, 28, C_TEXTE);
    fTexte(g_policeTexte, sDetail, rc.x + 20, rc.y + 44, 12, C_TEXTE_DOUX);

    /* Indicateur de niveau : 3 barres */
    for (i = 0; i < 3 && iNiveau > 0; i++) {
        DrawRectangle((int)(rc.x + rc.width - 112 + i * 8), (int)(rc.y + 18), 5, 14,
                      (i < iNiveau) ? C_CYAN : C_LIGNE);
    }
    if (sDroite != NULL) {
        fTexteDroite(g_policeTexte, sDroite, rc.x + rc.width - 48, rc.y + 44, 12, C_TEXTE_DOUX);
    }
    fFleche(rc.x + rc.width - 24, rc.y + rc.height * 0.5f, bHover ? C_CYAN : C_TEXTE_DOUX);

    return (bHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}

static void fRenduAccueil(void)
{
    static const char *s_aNomsEquipe[NB_COUREURS] = {
        "Flash McQueen", "Lewis Hamilton", "Francesco Bernoulli", "Cruz Ramirez"
    };
    static const int s_aNumsEquipe[NB_COUREURS] = {95, 44, 27, 51};
    static const OngletNav s_aOngletsAccueil[1] = {{"Menu principal", 0}};
    float y;
    int   i;

    fEntetePage("Piston Cup", "Directeur d'ecurie  -  Radiator Springs  -  Florida 500");

    /* --- Colonne menu --- */
    y = 112;
    fEnteteSection(MARGE, y, 400, "NOUVELLE COURSE");
    y += 24;
    for (i = 0; i < 3; i++) {
        Rectangle rc = {MARGE, y, 400, 72};
        if (fEntreeMenu(rc, s_aMenuCategories[i].sNom, s_aMenuCategories[i].sDetail,
                        s_aMenuCategories[i].sDepart, s_aMenuCategories[i].iNiveau)) {
            fDemarrerNouvellePartie(s_aMenuCategories[i].niveau);
        }
        y += 80;
    }

    y += 16;
    fEnteteSection(MARGE, y, 400, "PARTIE EN COURS");
    y += 24;
    if (fFichierExiste(CHEMIN_SAVE_BIN)) {
        if (fEntreeMenu((Rectangle){MARGE, y, 400, 72}, "Reprendre",
                        "Charger la derniere sauvegarde", NULL, 0)) {
            fReprendreSauvegarde();
        }
    } else {
        Rectangle rc = {MARGE, y, 400, 72};
        fRectArrondi(rc, RAYON, Fade(C_PANNEAU, 0.5f));
        fContour(rc, 1.0f, C_LIGNE_DOUCE);
        fTexte(g_policeTitre, "Reprendre", rc.x + 20, rc.y + 12, 28, C_LIGNE);
        fTexte(g_policeTexte, "Aucune sauvegarde disponible", rc.x + 20, rc.y + 44, 12, C_TEXTE_DOUX);
    }

    /* --- Panneau vitrine --- */
    {
        Rectangle rcHero = {448, 112, 816, 588};
        Rectangle rcVisu = {449, 113, 814, 300};
        float     yT;

        fPanneau(rcHero, NULL, "Saison Piston Cup  -  Florida International Speedway");
        DrawRectangleGradientV((int)rcVisu.x, (int)rcVisu.y, (int)rcVisu.width, (int)rcVisu.height,
                               Fade(C_ROUGE, 0.30f), Fade(C_ROUGE, 0.0f));
        fTexteDroite(g_policeTitre, "95", rcVisu.x + rcVisu.width - 24, rcVisu.y - 10, 300, Fade(C_TEXTE, 0.06f));
        /* ligne de piste */
        DrawRectangle((int)rcVisu.x, (int)(rcVisu.y + 262), (int)rcVisu.width, 1, C_LIGNE);
        fDessinerVoiture(rcVisu.x + 150, rcVisu.y + 96, 4.2f, C_ROUGE, 95);

        fTexte(g_policeGras, "LE PADDOCK VOUS ATTEND", rcVisu.x + 24, rcVisu.y + 20, 11, C_CYAN);
        fTexte(g_policeTitre, "43 voitures. 4 pilotes. Un seul podium.", rcVisu.x + 24, rcVisu.y + 36, 30, C_TEXTE);

        yT = rcVisu.y + rcVisu.height + 20;
        fTexteMultiligne(g_policeTexte,
            "Repondez aux appels radio de Doc Hudson, envoyez le bon pilote sur chaque incident, "
            "gerez les duos, l'usure des pneus et le carburant, et menez Radiator Springs sur le podium.",
            rcHero.x + 24, yT, 520, 14, 20, C_TEXTE);

        yT += 72;
        fEnteteSection(rcHero.x + 24, yT, rcHero.width - 48, "ECURIE RADIATOR SPRINGS");
        yT += 24;
        for (i = 0; i < NB_COUREURS; i++) {
            float     xC = rcHero.x + 24 + i * 194;
            Rectangle rc = {xC, yT, 186, 64};
            char      sPrenom[MAX_NOM], sNomFam[MAX_NOM], sNum[8];
            fSeparerNom(s_aNomsEquipe[i], sPrenom, sNomFam, MAX_NOM);
            fRectArrondi(rc, RAYON, C_PANNEAU_HAUT);
            DrawRectangle((int)rc.x, (int)rc.y, 3, (int)rc.height, fCouleurPilote(s_aNumsEquipe[i]));
            snprintf(sNum, sizeof(sNum), "%d", s_aNumsEquipe[i]);
            fTexteDroite(g_policeTitre, sNum, rc.x + rc.width - 12, rc.y + 14, 34, Fade(fCouleurPilote(s_aNumsEquipe[i]), 0.85f));
            fTexte(g_policeTexte, sPrenom, rc.x + 14, rc.y + 14, 12, C_TEXTE_DOUX);
            fTexte(g_policeGras, TextToUpper(sNomFam), rc.x + 14, rc.y + 30, 15, C_TEXTE);
        }
    }

    fBarreNavigation(s_aOngletsAccueil, 1, 0, "Choisissez une categorie pour lancer la course");
}

/* ========================================================================== */
/* ===== Ecran 2 : Course ===== */
/* ========================================================================== */

/* --- Carte ecurie (haut gauche) --- */
static void fCarteEcurie(Rectangle rc, const EtatCourse *pEtat)
{
    int  iLeader = fGetLeader(pEtat->coureurs);
    int  iPos    = (iLeader >= 0) ? pEtat->coureurs[iLeader].iPosition : NB_TOTAL_PILOTES;
    int  iDelta  = (iLeader >= 0) ? g_app.iPrevPosEquipe[iLeader] - iPos : 0;
    char sBuf[48];
    float x = rc.x + 12, w = rc.width - 24, y;

    fPanneau(rc, NULL, "Ecurie");

    /* Rang + variation */
    snprintf(sBuf, sizeof(sBuf), "P%02d", iPos);
    fTexte(g_policeTitre, sBuf, x, rc.y + 8, 30, C_TEXTE);
    fDelta(x + fLargeurTexte(g_policeTitre, sBuf, 30) + 8, rc.y + 18, iDelta, 12);
    fTexte(g_policeTexte, "Meilleur pilote", x, rc.y + 40, 11, C_TEXTE_DOUX);

    /* Embleme d'ecurie */
    {
        float cx = rc.x + rc.width - 34, cy = rc.y + 32;
        DrawCircle((int)cx, (int)cy, 22, C_PANNEAU_HAUT);
        DrawRing((Vector2){cx, cy}, 19, 21, 0, 360, 48, C_CYAN);
        fTexteCentre(g_policeTitre, "RS", (Rectangle){cx - 20, cy - 20, 40, 40}, 18, C_TEXTE);
    }

    y = rc.y + 58;
    fTexte(g_policeGras, "Radiator Springs", x, y, 15, C_TEXTE);
    y += 20;
    fLigneTableau(x, y, w, "Categorie", pEtat->difficulte.sNom, C_TEXTE);
    y += 20;
    snprintf(sBuf, sizeof(sBuf), "%d pts", pEtat->iScoreEquipe);
    fLigneTableau(x, y, w, "Score equipe", sBuf, (pEtat->iScoreEquipe < 0) ? C_ROUGE : C_CYAN);
    y += 20;
    snprintf(sBuf, sizeof(sBuf), "%s", (iPos <= 3) ? "Atteint" : "P03 ou mieux");
    fLigneTableau(x, y, w, "Objectif podium", sBuf, (iPos <= 3) ? C_VERT : C_TEXTE);
}

/* --- Classement (bas gauche) --- */
static void fCarteClassement(Rectangle rc, const EtatCourse *pEtat)
{
    int   iStart = 1 + g_app.iScrollPeloton;
    int   iFin   = (iStart + 17 > NB_TOTAL_PILOTES) ? NB_TOTAL_PILOTES : iStart + 17;
    int   iLigne = 0;
    int   iPos, j;
    float x  = rc.x + 8;
    float w  = rc.width - 16;
    float y0 = rc.y + 60;
    char  sBuf[48];

    fPanneau(rc, "Classement", "Peloton 43 voitures");
    snprintf(sBuf, sizeof(sBuf), "P%02d - P%02d", iStart, iFin);
    fTexteDroite(g_policeGras, sBuf, rc.x + rc.width - 12, rc.y + 14, 12, C_TEXTE_DOUX);

    /* En-tetes de colonnes */
    fTexte(g_policeGras, "POS", x + 4, rc.y + 40, 10, C_TEXTE_DOUX);
    fTexte(g_policeGras, "PILOTE", x + 46, rc.y + 40, 10, C_TEXTE_DOUX);
    fTexteDroite(g_policeGras, "NO", x + w - 44, rc.y + 40, 10, C_TEXTE_DOUX);
    fTexteDroite(g_policeGras, "+/-", x + w - 4, rc.y + 40, 10, C_TEXTE_DOUX);

    for (iPos = iStart; iPos <= NB_TOTAL_PILOTES && iLigne < 18; iPos++) {
        float y       = y0 + iLigne * H_LIGNE_CLAS;
        int   bTrouve = 0;
        const char *sNom  = "";
        int   iNum = 0, iDelta = 0, bEquipe = 0, bRival = 0;

        for (j = 0; j < NB_COUREURS; j++) {
            if (pEtat->coureurs[j].iPosition == iPos) {
                sNom = pEtat->coureurs[j].sNom; iNum = pEtat->coureurs[j].iNumero;
                iDelta = g_app.iPrevPosEquipe[j] - iPos; bEquipe = 1; bTrouve = 1;
                break;
            }
        }
        if (!bTrouve) {
            for (j = 0; j < NB_ADVERSAIRES; j++) {
                if (pEtat->adversaires[j].iPosition == iPos) {
                    sNom = pEtat->adversaires[j].sNom; iNum = pEtat->adversaires[j].iNumero;
                    iDelta = g_app.iPrevPosAdv[j] - iPos; bRival = pEtat->adversaires[j].bRivalPrincipal;
                    bTrouve = 1;
                    break;
                }
            }
        }

        if (bEquipe) DrawRectangle((int)x, (int)y, (int)w, H_LIGNE_CLAS - 1, Fade(fCouleurPilote(iNum), 0.14f));
        else if (iLigne % 2 == 1) DrawRectangle((int)x, (int)y, (int)w, H_LIGNE_CLAS - 1, Fade(C_TEXTE, 0.02f));

        snprintf(sBuf, sizeof(sBuf), "%02d", iPos);
        fTexte(g_policeTitre, sBuf, x + 4, y + 3, 14, (iPos <= 3) ? C_TEXTE : C_TEXTE_DOUX);
        DrawRectangle((int)(x + 34), (int)(y + 4), 3, H_LIGNE_CLAS - 9,
                      bEquipe ? fCouleurPilote(iNum) : (bRival ? C_TEXTE_DOUX : C_LIGNE));
        if (bTrouve) {
            fTexte(bEquipe ? g_policeGras : g_policeTexte, sNom, x + 46, y + 3, 12,
                   (bEquipe || bRival) ? C_TEXTE : C_TEXTE_DOUX);
            snprintf(sBuf, sizeof(sBuf), "%d", iNum);
            fTexteDroite(g_policeTexte, sBuf, x + w - 44, y + 3, 12, C_TEXTE_DOUX);
            if (iDelta != 0) {
                char sD[8];
                float fW;
                snprintf(sD, sizeof(sD), "%d", (iDelta > 0) ? iDelta : -iDelta);
                fW = fLargeurTexte(g_policeGras, sD, 11) + 11;
                fDelta(x + w - 4 - fW, y + 4, iDelta, 11);
            }
        }
        iLigne++;
    }

    /* Defilement */
    if (fBoutonFleche((Rectangle){rc.x + rc.width - 64, rc.y + rc.height - 24, 24, 20}, 1,
                      g_app.iScrollPeloton > 0)) {
        fDefilerPeloton(-5);
    }
    if (fBoutonFleche((Rectangle){rc.x + rc.width - 36, rc.y + rc.height - 24, 24, 20}, 0,
                      g_app.iScrollPeloton < 25)) {
        fDefilerPeloton(5);
    }
}

/* --- Carte pilote (centre) --- */
static void fCartePilote(Rectangle rc, int i, const EtatCourse *pEtat, const Evenement *pEvt)
{
    static const char *s_aLabelsStats[4] = {"VIT", "END", "TEC", "MEN"};
    const Coureur *c       = &pEtat->coureurs[i];
    int            bHover  = fGererClicPilote(rc, i);
    int            bSel    = (g_app.iPiloteSel == i);
    int            bDispo  = (c->bDisponible && !c->bAbandonne);
    int            iDelta  = g_app.iPrevPosEquipe[i] - c->iPosition;
    int            iPneus  = 100 - c->iUsure;
    Color          colEq   = fCouleurPilote(c->iNumero);
    float          x       = rc.x + 10;
    float          w       = rc.width - 20;
    float          y;
    int            k;
    char           sBuf[48];
    char           sPrenom[MAX_NOM], sNomFam[MAX_NOM];

    /* Fond */
    fRectArrondi(rc, RAYON, bHover ? C_PANNEAU_SURV : C_PANNEAU);
    fContour(rc, bSel ? 2.0f : 1.0f, bSel ? C_CYAN : (bHover ? C_TEXTE_DOUX : C_LIGNE_DOUCE));

    /* Rang + variation */
    snprintf(sBuf, sizeof(sBuf), "P%02d", c->iPosition);
    fTexte(g_policeTitre, sBuf, x, rc.y + 8, 24, c->bAbandonne ? C_TEXTE_DOUX : C_TEXTE);
    if (!c->bAbandonne) {
        fDelta(x + fLargeurTexte(g_policeTitre, sBuf, 24) + 6, rc.y + 15, iDelta, 11);
    }
    snprintf(sBuf, sizeof(sBuf), "/ %d", NB_TOTAL_PILOTES);
    fTexteDroite(g_policeTexte, sBuf, x + w, rc.y + 15, 11, C_TEXTE_DOUX);

    /* Portrait */
    fDessinerPortrait((Rectangle){rc.x + 1, rc.y + 38, rc.width - 2, 80}, c->iNumero, 1.0f);

    /* Nom */
    fSeparerNom(c->sNom, sPrenom, sNomFam, MAX_NOM);
    y = rc.y + 124;
    fTexte(g_policeTexte, sPrenom, x, y, 12, C_TEXTE_DOUX);
    {
        const char *sMaj   = TextToUpper(sNomFam);
        float       fTaille = 17;
        while (fTaille > 11 && fLargeurTexte(g_policeGras, sMaj, fTaille) > w) fTaille -= 1;
        fTexte(g_policeGras, sMaj, x, y + 14, fTaille, C_TEXTE);
    }

    /* Statistiques 2 x 2, stat cle en evidence */
    y = rc.y + 158;
    for (k = 0; k < 4; k++) {
        float xs   = x + (k % 2) * (w * 0.5f + 2);
        float ys   = y + (k / 2) * 24;
        int   bCle = (pEvt != NULL && fCompareString(pEvt->sStatCle, s_aClesStats[k]) == 0);
        Rectangle rcS = {xs, ys, w * 0.5f - 2, 21};

        fRectArrondi(rcS, 2.0f, bCle ? Fade(C_CYAN, 0.16f) : C_PANNEAU_HAUT);
        fTexte(g_policeGras, s_aLabelsStats[k], xs + 6, ys + 5, 10, bCle ? C_CYAN : C_TEXTE_DOUX);
        snprintf(sBuf, sizeof(sBuf), "%d", fStatParCle(c, k));
        fTexteDroite(g_policeTitre, sBuf, xs + rcS.width - 6, ys + 2, 17, bCle ? C_CYAN : C_TEXTE);
    }

    /* Jauges */
    y = rc.y + 212;
    fTexte(g_policeTexte, "Pneus", x, y, 11, C_TEXTE_DOUX);
    snprintf(sBuf, sizeof(sBuf), "%d%%", iPneus);
    fTexteDroite(g_policeGras, sBuf, x + w, y, 11, (iPneus < 30) ? C_ROUGE : C_TEXTE);
    fJauge(x, y + 15, w, iPneus);
    y += 21;
    fTexte(g_policeTexte, "Carburant", x, y, 11, C_TEXTE_DOUX);
    snprintf(sBuf, sizeof(sBuf), "%d%%", c->iCarburant);
    fTexteDroite(g_policeGras, sBuf, x + w, y, 11, (c->iCarburant < 30) ? C_ROUGE : C_TEXTE);
    fJauge(x, y + 15, w, c->iCarburant);
    y += 22;
    fTexte(g_policeTexte, "Mental", x, y, 11, C_TEXTE_DOUX);
    fTexteDroite(g_policeGras, fNomEtatMental(c->etatMental), x + w, y, 11,
                 (c->etatMental == MENTAL_OK) ? C_TEXTE : C_ORANGE);

    /* Pied : voiture + statut */
    {
        float yPied = rc.y + rc.height - H_PIED;
        DrawRectangle((int)rc.x + 1, (int)yPied, (int)rc.width - 2, 1, C_LIGNE_DOUCE);
        DrawRectangle((int)x, (int)yPied + 9, 3, 10, colEq);
        snprintf(sBuf, sizeof(sBuf), "Voiture %d", c->iNumero);
        fTexte(g_policeTexte, sBuf, x + 9, yPied + 8, 11, C_TEXTE_DOUX);

        if (c->bAbandonne) {
            fPastille(x + w, yPied + 6, "ABANDON", C_ROUGE);
        } else if (!c->bDisponible) {
            snprintf(sBuf, sizeof(sBuf), "MISSION %dT", c->iToursMissionRestants);
            fPastille(x + w, yPied + 6, sBuf, C_ORANGE);
        } else if (bSel) {
            fPastille(x + w, yPied + 6, "CHOISI", C_CYAN);
        } else {
            fPastille(x + w, yPied + 6, "DISPO", C_VERT);
        }
    }

    /* Voile sur les pilotes indisponibles */
    if (!bDispo) {
        fRectArrondi(rc, RAYON, Fade(C_NOIR, 0.35f));
    }
    if (bSel) DrawRectangle((int)rc.x, (int)rc.y, (int)rc.width, 3, C_CYAN);
}

/* --- Carte "Preparation de l'intervention" --- */
static void fCartePreparation(Rectangle rc, const EtatCourse *pEtat, const Evenement *pEvt)
{
    static const char *s_aApproches[3]    = {"Prudent", "Equilibre", "Agressif"};
    static const char *s_aApprochesSub[3] = {"Seuil +2, gain reduit", "Risque standard", "Seuil -2, gain maximal"};
    static const ApprocheTactique s_aValeurs[3] = {APPROCHE_PRUDENT, APPROCHE_EQUILIBRE, APPROCHE_AGRESSIF};
    float x = rc.x + 12, w = rc.width - 24;
    char  sBuf[96];
    int   i;

    fPanneau(rc, NULL, "Preparation de l'intervention");

    if (pEvt == NULL) {
        fTexteCentre(g_policeTexte, "Aucun appel radio en attente.", rc, 14, C_TEXTE_DOUX);
        return;
    }

    snprintf(sBuf, sizeof(sBuf), "Tour %d  -  %s", pEtat->iTourActuel + 1,
             pEvt->bEstSecondaire ? "Appel urgent #2" : "Appel principal");
    fTexteDroite(g_policeTexte, sBuf, rc.x + rc.width - 12, rc.y + rc.height - H_PIED + 8, 12, C_TEXTE_DOUX);

    /* Vignette circuit */
    {
        Rectangle rcC = {x, rc.y + 12, 180, 104};
        float     cx  = rcC.x + 98, cy = rcC.y + 54, rx = 66, ry = 34;
        Vector2   p;
        int       j;

        fRectArrondi(rcC, RAYON, C_PANNEAU_HAUT);
        fDessinerOvale(cx, cy, rx, ry, 5.0f, (Color){38, 62, 72, 255});
        fDessinerOvale(cx, cy, rx, ry, 1.5f, C_TEXTE_DOUX);
        /* ligne de depart */
        DrawRectangle((int)cx - 1, (int)(cy + ry - 5), 3, 10, C_TEXTE);
        for (j = 0; j < NB_ADVERSAIRES; j++) {
            p = fPointOvale(cx, cy, rx, ry, pEtat->adversaires[j].iPosition);
            DrawCircleV(p, 1.6f, Fade(C_TEXTE_DOUX, 0.7f));
        }
        for (j = 0; j < NB_COUREURS; j++) {
            if (pEtat->coureurs[j].bAbandonne) continue;
            p = fPointOvale(cx, cy, rx, ry, pEtat->coureurs[j].iPosition);
            DrawCircleV(p, 4.0f, C_NOIR);
            DrawCircleV(p, 3.0f, fCouleurPilote(pEtat->coureurs[j].iNumero));
        }
        fDessinerDrapeau(rcC.x + 14, rcC.y + 12, 22, 14, pEvt->type);
    }

    /* Titre + description */
    {
        float xt = x + 196, wt = w - 196;
        Color colEvt = fCouleurEvenement(pEvt->type);
        DrawRectangle((int)xt, (int)rc.y + 14, 3, 18, colEvt);
        fTexte(g_policeTitre, fNomTypeEvenement(pEvt->type), xt + 10, rc.y + 12, 22, C_TEXTE);
        snprintf(sBuf, sizeof(sBuf), "%s  -  %s",
                 pEvt->bEstSecondaire ? "Appel secondaire" : "Evenement en piste",
                 pEvt->bAutoriseDuo ? "Duo autorise" : "Intervention solo");
        fTexte(g_policeTexte, sBuf, xt + 10, rc.y + 38, 11, pEvt->bAutoriseDuo ? C_CYAN : C_TEXTE_DOUX);
        fTexteMultiligne(g_policeTexte, pEvt->sDescription, xt, rc.y + 58, wt, 13, 16, C_TEXTE);
    }

    /* Bandeau d'enjeux : 5 chiffres-cles */
    {
        float yK = rc.y + 126, wK = w / 5.0f;
        const char *aLabels[5] = {"STAT CLE", "DIFFICULTE", "REUSSITE", "ECHEC", "IMMOBILISATION"};

        DrawRectangle((int)x, (int)yK - 4, (int)w, 1, C_LIGNE_DOUCE);
        for (i = 0; i < 5; i++) {
            float xk = x + i * wK;
            if (i > 0) DrawRectangle((int)xk, (int)yK + 4, 1, 32, C_LIGNE_DOUCE);
            fTexte(g_policeGras, aLabels[i], xk + ((i > 0) ? 12 : 0), yK + 4, 10, C_TEXTE_DOUX);
        }
        {
            char sCle[MAX_STAT_CLE];
            snprintf(sCle, sizeof(sCle), "%s", pEvt->sStatCle);
            if (sCle[0] != '\0') sCle[0] = (char)toupper((unsigned char)sCle[0]);
            fTexte(g_policeGras, sCle, x, yK + 20, 14, C_CYAN);
        }
        for (i = 0; i < 5; i++) {
            DrawRectangle((int)(x + wK + 12 + i * 14), (int)(yK + 23), 10, 10,
                          (i < pEvt->iDifficulte) ? C_TEXTE : C_LIGNE);
        }
        snprintf(sBuf, sizeof(sBuf), "+%d places", pEvt->iBonusPlaces);
        fTexte(g_policeGras, sBuf, x + 2 * wK + 12, yK + 20, 14, C_VERT);
        snprintf(sBuf, sizeof(sBuf), "-%d places", (int)(pEvt->iMalusPlaces * pEtat->difficulte.fMultiEffet));
        fTexte(g_policeGras, sBuf, x + 3 * wK + 12, yK + 20, 14, C_ROUGE);
        if (pEvt->iDureeMission <= 0) snprintf(sBuf, sizeof(sBuf), "Aucune");
        else snprintf(sBuf, sizeof(sBuf), "%d tour%s", pEvt->iDureeMission, (pEvt->iDureeMission > 1) ? "s" : "");
        fTexte(g_policeGras, sBuf, x + 4 * wK + 12, yK + 20, 14, C_TEXTE);
        DrawRectangle((int)x, (int)yK + 44, (int)w, 1, C_LIGNE_DOUCE);
    }

    /* Ligne 1 : soutien duo */
    {
        float yL = rc.y + 182;
        float xB = x + 108;
        float wB = (w - 108 - 3 * ESPACE) / 4.0f;

        fTexte(g_policeGras, "Soutien duo", x, yL + 4, 12, C_TEXTE);
        fTexte(g_policeTexte, "Coequipier", x, yL + 20, 11, C_TEXTE_DOUX);

        if (pEvt->bAutoriseDuo && g_app.iPiloteSel >= 0) {
            int iNumPrinc = pEtat->coureurs[g_app.iPiloteSel].iNumero;
            if (fBoutonChoix((Rectangle){xB, yL, wB, 38}, "Solo", "Aucun soutien",
                             C_TEXTE_DOUX, g_app.iSoutienSel == -1)) {
                g_app.iSoutienSel = -1;
            }
            xB += wB + ESPACE;
            for (i = 0; i < NB_COUREURS; i++) {
                const Coureur *c = &pEtat->coureurs[i];
                if (i != g_app.iPiloteSel && c->bDisponible && !c->bAbandonne) {
                    int         iType = 0;
                    const char *sAff  = fTexteAffinite(iNumPrinc, c->iNumero, &iType);
                    char        sPrenom[MAX_NOM], sNomFam[MAX_NOM], sLab[48];
                    Color       colAff = (iType > 0) ? C_VERT : ((iType < 0) ? C_ROUGE : C_TEXTE_DOUX);

                    fSeparerNom(c->sNom, sPrenom, sNomFam, MAX_NOM);
                    snprintf(sLab, sizeof(sLab), "#%d %s", c->iNumero, sPrenom[0] ? sPrenom : sNomFam);
                    if (fBoutonChoix((Rectangle){xB, yL, wB, 38}, sLab, sAff, colAff,
                                     g_app.iSoutienSel == i)) {
                        g_app.iSoutienSel = i;
                    }
                    xB += wB + ESPACE;
                }
            }
        } else {
            Rectangle rcInfo = {xB, yL, w - 108, 38};
            fRectArrondi(rcInfo, RAYON, Fade(C_PANNEAU_HAUT, 0.6f));
            fTexte(g_policeTexte,
                   pEvt->bAutoriseDuo ? "Selectionnez d'abord un pilote principal."
                                      : "Intervention solo uniquement pour cet appel.",
                   rcInfo.x + 12, rcInfo.y + 12, 12, C_TEXTE_DOUX);
        }
    }

    /* Ligne 2 : approche tactique */
    {
        float yL = rc.y + 228;
        float xB = x + 108;
        float wB = (w - 108 - 2 * ESPACE) / 3.0f;

        fTexte(g_policeGras, "Approche", x, yL + 4, 12, C_TEXTE);
        fTexte(g_policeTexte, "Prise de risque", x, yL + 20, 11, C_TEXTE_DOUX);
        for (i = 0; i < 3; i++) {
            Color colSous = (i == 0) ? C_VERT : ((i == 2) ? C_ROUGE : C_TEXTE_DOUX);
            if (fBoutonChoix((Rectangle){xB + i * (wB + ESPACE), yL, wB, 38},
                             s_aApproches[i], s_aApprochesSub[i], colSous,
                             g_app.approcheSel == s_aValeurs[i])) {
                g_app.approcheSel = s_aValeurs[i];
            }
        }
    }
}

/* --- Element de liste a accent (colonne droite) --- */
static float fElementListe(float x, float y, float w, Color colAccent,
                           const char *sTitre, const char *sCorps, const char *sNote,
                           Color colCorps, int bFlash)
{
    float h;
    float hCorps = 0.0f;
    float fWTexte = w - 24;

    /* Mesure du corps (dessin hors champ pour connaitre la hauteur) */
    if (sCorps != NULL) {
        hCorps = fTexteMultiligne(g_policeTexte, sCorps, -4000, -4000, fWTexte, 12, 16, BLANK);
    }
    h = 12 + 16 + hCorps + ((sNote != NULL) ? 18 : 0) + 8;

    DrawRectangle((int)x, (int)y, (int)w, (int)h, bFlash ? Fade(colAccent, 0.16f) : C_PANNEAU_HAUT);
    DrawRectangle((int)x, (int)y, 3, (int)h, colAccent);
    fTexte(g_policeGras, sTitre, x + 14, y + 10, 13, C_TEXTE);
    if (sCorps != NULL) {
        fTexteMultiligne(g_policeTexte, sCorps, x + 14, y + 29, fWTexte, 12, 16, colCorps);
    }
    if (sNote != NULL) {
        fTexteMultiligne(g_policeTexte, sNote, x + 14, y + 30 + hCorps, fWTexte, 11, 14, C_TEXTE_DOUX);
    }
    return h;
}

/* --- Colonne "Radio et evenements" --- */
static void fCarteRadio(Rectangle rc, const EtatCourse *pEtat, const Evenement *pEvt)
{
    float x = rc.x + 12, w = rc.width - 24;
    float y = rc.y + 44;
    int   i, iNbMission = 0;
    char  sBuf[160], sTitre[64];
    int   bFlash = (g_app.fFlashTimer > 0.0f && sinf(g_app.fTempsCourse * 14.0f) > 0.0f);

    fPanneau(rc, "Radio et evenements", "Pit wall  -  Doc Hudson");

    /* Maintenant */
    fEnteteSection(x, y, w, "MAINTENANT");
    y += 20;
    if (pEvt != NULL) {
        snprintf(sBuf, sizeof(sBuf), "Stat cle : %s  -  Difficulte %d/5", pEvt->sStatCle, pEvt->iDifficulte);
        y += fElementListe(x, y, w, fCouleurEvenement(pEvt->type), fNomTypeEvenement(pEvt->type),
                           sBuf, NULL, C_TEXTE_DOUX, 0);
    } else {
        y += fElementListe(x, y, w, C_LIGNE, "Aucun appel", "La piste est calme.", NULL, C_TEXTE_DOUX, 0);
    }

    /* Doc Hudson */
    y += 16;
    fEnteteSection(x, y, w, "DOC HUDSON");
    y += 20;
    y += fElementListe(x, y, w, g_app.colRadioDoc, "Message radio", g_app.sRadioDoc,
                       g_app.sCommentaireDoc, C_TEXTE, bFlash);

    /* Pilotes en mission */
    y += 16;
    fEnteteSection(x, y, w, "PILOTES EN MISSION");
    y += 20;
    for (i = 0; i < NB_COUREURS; i++) {
        const Coureur *c = &pEtat->coureurs[i];
        if (c->bAbandonne) {
            snprintf(sTitre, sizeof(sTitre), "#%d %s", c->iNumero, c->sNom);
            y += fElementListe(x, y, w, C_ROUGE, sTitre, "Abandon - voiture hors course", NULL, C_ROUGE, 0) + 4;
            iNbMission++;
        } else if (!c->bDisponible) {
            snprintf(sTitre, sizeof(sTitre), "#%d %s", c->iNumero, c->sNom);
            snprintf(sBuf, sizeof(sBuf), "%s  -  %d tour%s", c->sMission, c->iToursMissionRestants,
                     (c->iToursMissionRestants > 1) ? "s" : "");
            y += fElementListe(x, y, w, fCouleurPilote(c->iNumero), sTitre, sBuf, NULL, C_TEXTE_DOUX, 0) + 4;
            iNbMission++;
        }
    }
    if (iNbMission == 0) {
        fTexte(g_policeTexte, "Les 4 pilotes sont disponibles.", x, y + 2, 12, C_TEXTE_DOUX);
        y += 22;
    }

    /* Affinites duo (en bas de colonne) */
    {
        float yA = rc.y + rc.height - H_PIED - 90;
        if (y + 8 < yA) {
            fEnteteSection(x, yA, w, "AFFINITES DUO");
            yA += 22;
            DrawRectangle((int)x, (int)yA, 3, 14, C_VERT);
            fTexte(g_policeTexte, "#95 + #51", x + 12, yA, 12, C_TEXTE);
            fTexteDroite(g_policeGras, "Synergie +3", x + w, yA, 12, C_VERT);
            yA += 20;
            DrawRectangle((int)x, (int)yA, 3, 14, C_ROUGE);
            fTexte(g_policeTexte, "#95 + #27", x + 12, yA, 12, C_TEXTE);
            fTexteDroite(g_policeGras, "Clash d'ego -2", x + w, yA, 12, C_ROUGE);
            yA += 20;
            DrawRectangle((int)x, (int)yA, 3, 14, C_TEXTE_DOUX);
            fTexte(g_policeTexte, "Autres duos", x + 12, yA, 12, C_TEXTE);
            fTexteDroite(g_policeGras, "Soutien +1", x + w, yA, 12, C_TEXTE_DOUX);
        }
    }
}

static void fRenduCourse(void)
{
    static const OngletNav s_aOnglets[5] = {
        {"Course", 0}, {"Stats et affinites", 1}, {"Peloton", 2}, {"Pause", 3}, {"Sauvegarder et quitter", 4}
    };
    EtatCourse      *pEtat = g_app.pEtat;
    const Evenement *pEvt;
    int              i, iClic, iDispo;
    char             sBuf[96], sSous[96];

    if (pEtat == NULL) return;

    fGererMolettePeloton();
    pEvt   = fEvenementCourant(pEtat);
    iDispo = fNbPilotesDispo(pEtat);

    /* --- Entete --- */
    snprintf(sBuf, sizeof(sBuf), "Florida 500  -  Radiator Springs  -  Categorie %s", pEtat->difficulte.sNom);
    fEntetePage("Course", sBuf);

    {
        float xK = 600;
        int   k;
        snprintf(sBuf, sizeof(sBuf), "%d / %d", pEtat->iTourActuel + 1, pEtat->difficulte.iNbTours);
        fChiffreCle(xK, 14, "TOUR", sBuf, (g_app.fTransitionTour > 0.0f) ? C_CYAN : C_TEXTE);
        for (k = 0; k < pEtat->difficulte.iNbTours; k++) {
            DrawRectangle((int)xK + k * 9, 60, 7, 3, (k <= pEtat->iTourActuel) ? C_CYAN : C_LIGNE);
        }
        DrawRectangle((int)xK + 120, 18, 1, 44, C_LIGNE_DOUCE);
        snprintf(sBuf, sizeof(sBuf), "%d", pEtat->iScoreEquipe);
        fChiffreCle(xK + 136, 14, "SCORE EQUIPE", sBuf, C_TEXTE);
        DrawRectangle((int)xK + 232, 18, 1, 44, C_LIGNE_DOUCE);
        snprintf(sBuf, sizeof(sBuf), "%d / %d", iDispo, NB_COUREURS);
        fChiffreCle(xK + 248, 14, "PILOTES LIBRES", sBuf, (iDispo == 0) ? C_ROUGE : C_TEXTE);
    }

    /* --- Bouton d'action principal --- */
    {
        Rectangle rcAction = {X_DROITE, 12, W_DROITE, 56};
        if (iDispo > 0) {
            if (g_app.iPiloteSel >= 0) {
                const Coureur *c = &pEtat->coureurs[g_app.iPiloteSel];
                if (g_app.iSoutienSel >= 0) {
                    snprintf(sSous, sizeof(sSous), "%s + #%d, approche %s", c->sNom,
                             pEtat->coureurs[g_app.iSoutienSel].iNumero,
                             (g_app.approcheSel == APPROCHE_PRUDENT) ? "Prudent" :
                             (g_app.approcheSel == APPROCHE_AGRESSIF) ? "Agressif" : "Equilibre");
                } else {
                    snprintf(sSous, sizeof(sSous), "%s, approche %s", c->sNom,
                             (g_app.approcheSel == APPROCHE_PRUDENT) ? "Prudent" :
                             (g_app.approcheSel == APPROCHE_AGRESSIF) ? "Agressif" : "Equilibre");
                }
            } else {
                snprintf(sSous, sizeof(sSous), "Cliquez sur une carte pilote disponible");
            }
            if (fBoutonAction(rcAction,
                              (g_app.iPiloteSel >= 0) ? "Envoyer en mission" : "Choisissez un pilote",
                              sSous, BTN_PRIMAIRE, g_app.iPiloteSel >= 0)) {
                fValiderActionTour(0);
            }
        } else {
            if (fBoutonAction(rcAction, "Subir l'incident", "Aucun pilote libre : -4 places, -5 pts",
                              BTN_DANGER, 1)) {
                fValiderActionTour(1);
            }
        }
        if (g_app.ecran != ECRAN_COURSE) return; /* course terminee pendant l'action */
        pEvt = fEvenementCourant(pEtat);
    }

    /* --- Colonne gauche --- */
    fCarteEcurie((Rectangle){X_GAUCHE, Y_CONTENU, W_GAUCHE, 168}, pEtat);
    fCarteClassement((Rectangle){X_GAUCHE, Y_CONTENU + 176, W_GAUCHE, 448}, pEtat);

    /* --- Centre : 4 cartes pilotes + preparation --- */
    for (i = 0; i < NB_COUREURS; i++) {
        Rectangle rcCarte = {X_CENTRE + i * 152.0f, Y_CONTENU, 144, 300};
        fCartePilote(rcCarte, i, pEtat, pEvt);
    }
    fCartePreparation((Rectangle){X_CENTRE, Y_CONTENU + 308, W_CENTRE, 316}, pEtat, pEvt);

    /* --- Colonne droite --- */
    fCarteRadio((Rectangle){X_DROITE, Y_CONTENU, W_DROITE, 624}, pEtat, pEvt);

    /* --- Navigation --- */
    snprintf(sBuf, sizeof(sBuf), "%s  -  Tour %d / %d  -  %d pts", pEtat->difficulte.sNom,
             pEtat->iTourActuel + 1, pEtat->difficulte.iNbTours, pEtat->iScoreEquipe);
    iClic = fBarreNavigation(s_aOnglets, 5, 0, sBuf);
    if (iClic == 1) g_app.modal = MODAL_STATS;
    else if (iClic == 2) g_app.modal = MODAL_PELOTON;
    else if (iClic == 3) g_app.modal = MODAL_PAUSE;
    else if (iClic == 4) g_app.modal = MODAL_QUITTER;
}

/* ========================================================================== */
/* ===== Modals ===== */
/* ========================================================================== */

/* Cadre de modal : panneau opaque + titre + sous-titre. */
static void fCadreModal(Rectangle rc, const char *sTitre, const char *sSous)
{
    fRectArrondi(rc, RAYON, (Color){20, 38, 47, 255});
    fContour(rc, 1.0f, C_LIGNE);
    DrawRectangle((int)rc.x, (int)rc.y, (int)rc.width, 3, C_CYAN);
    fTexte(g_policeTitre, sTitre, rc.x + 24, rc.y + 20, 30, C_TEXTE);
    if (sSous != NULL) fTexte(g_policeTexte, sSous, rc.x + 24, rc.y + 54, 12, C_TEXTE_DOUX);
}

static void fModalStats(const EtatCourse *pEtat)
{
    static const char *s_aLabels[4] = {"Vitesse", "Endurance", "Technique", "Mental"};
    Rectangle rc = {160, 64, 960, 640};
    char      sBuf[64];
    float     y;
    int       i, k;

    fCadreModal(rc, "Stats et affinites", "Telemetrie, traits de caractere et affinites de duo");

    y = rc.y + 84;
    for (i = 0; i < NB_COUREURS; i++) {
        const Coureur *c   = &pEtat->coureurs[i];
        Rectangle      rcL = {rc.x + 24, y, rc.width - 48, 92};
        char           sPrenom[MAX_NOM], sNomFam[MAX_NOM];

        fRectArrondi(rcL, RAYON, C_PANNEAU_HAUT);
        fDessinerPortrait((Rectangle){rcL.x, rcL.y, 150, rcL.height}, c->iNumero, 1.05f);

        fSeparerNom(c->sNom, sPrenom, sNomFam, MAX_NOM);
        fTexte(g_policeTexte, sPrenom, rcL.x + 166, rcL.y + 14, 12, C_TEXTE_DOUX);
        fTexte(g_policeGras, TextToUpper(sNomFam), rcL.x + 166, rcL.y + 30, 17, C_TEXTE);
        snprintf(sBuf, sizeof(sBuf), "#%d  -  P%02d / %d", c->iNumero, c->iPosition, NB_TOTAL_PILOTES);
        fTexte(g_policeTexte, sBuf, rcL.x + 166, rcL.y + 56, 12, C_TEXTE_DOUX);

        for (k = 0; k < 4; k++) {
            float xs = rcL.x + 340 + k * 92;
            int   v  = fStatParCle(c, k);
            fTexte(g_policeGras, s_aLabels[k], xs, rcL.y + 18, 10, C_TEXTE_DOUX);
            snprintf(sBuf, sizeof(sBuf), "%d", v);
            fTexte(g_policeTitre, sBuf, xs, rcL.y + 34, 24, C_TEXTE);
            DrawRectangle((int)xs, (int)rcL.y + 64, 76, 3, C_LIGNE);
            DrawRectangle((int)xs, (int)rcL.y + 64, 76 * v / STAT_MAX, 3, fCouleurPilote(c->iNumero));
        }

        {
            float xd = rcL.x + 712, wd = rcL.width - 712 - 16;
            fTexte(g_policeGras, "MENTAL", xd, rcL.y + 14, 10, C_TEXTE_DOUX);
            fPastille(xd + wd, rcL.y + 11, fNomEtatMental(c->etatMental),
                      (c->etatMental == MENTAL_OK) ? C_VERT : C_ORANGE);
            fTexteMultiligne(g_policeTexte, c->sDefaut, xd, rcL.y + 38, wd, 12, 16, C_TEXTE);
        }
        y += 100;
    }

    y += 8;
    fEnteteSection(rc.x + 24, y, rc.width - 48, "AFFINITES DUO  -  DRAPEAU ROUGE ET STRATEGIE");
    y += 24;
    {
        const char *aDuos[3]  = {"Flash McQueen #95  +  Cruz Ramirez #51",
                                 "Flash McQueen #95  +  Francesco Bernoulli #27",
                                 "Toute autre combinaison"};
        const char *aEffet[3] = {"Synergie  +3", "Clash d'ego  -2", "Soutien  +1"};
        Color       aCol[3]   = {C_VERT, C_ROUGE, C_TEXTE_DOUX};
        for (i = 0; i < 3; i++) {
            float wC = (rc.width - 48 - 2 * ESPACE) / 3.0f;
            Rectangle rcA = {rc.x + 24 + i * (wC + ESPACE), y, wC, 52};
            fRectArrondi(rcA, RAYON, C_PANNEAU_HAUT);
            DrawRectangle((int)rcA.x, (int)rcA.y, 3, (int)rcA.height, aCol[i]);
            fTexte(g_policeTexte, aDuos[i], rcA.x + 14, rcA.y + 10, 12, C_TEXTE);
            fTexte(g_policeGras, aEffet[i], rcA.x + 14, rcA.y + 28, 13, aCol[i]);
        }
    }

    if (fBouton((Rectangle){rc.x + rc.width - 184, rc.y + rc.height - 52, 160, 36}, "Fermer",
                BTN_SECONDAIRE, 1, 1)) {
        g_app.modal = MODAL_AUCUN;
    }
}

static void fModalPeloton(const EtatCourse *pEtat)
{
    Rectangle rc = {160, 40, 960, 676};
    int       iPos, j, idx = 0;
    char      sBuf[64];

    fCadreModal(rc, "Peloton", "Classement complet des 43 voitures");

    for (iPos = 1; iPos <= NB_TOTAL_PILOTES; iPos++) {
        int   iCol = idx / 22, iRow = idx % 22;
        float x = rc.x + 24 + iCol * 464;
        float y = rc.y + 80 + iRow * 24;
        float w = 448;
        const char *sNom = NULL;
        int   iNum = 0, bEquipe = 0, bRival = 0;

        for (j = 0; j < NB_COUREURS; j++) {
            if (pEtat->coureurs[j].iPosition == iPos) {
                sNom = pEtat->coureurs[j].sNom; iNum = pEtat->coureurs[j].iNumero; bEquipe = 1;
                break;
            }
        }
        if (sNom == NULL) {
            for (j = 0; j < NB_ADVERSAIRES; j++) {
                if (pEtat->adversaires[j].iPosition == iPos) {
                    sNom = pEtat->adversaires[j].sNom; iNum = pEtat->adversaires[j].iNumero;
                    bRival = pEtat->adversaires[j].bRivalPrincipal;
                    break;
                }
            }
        }
        if (sNom == NULL) continue;

        if (bEquipe) DrawRectangle((int)x, (int)y, (int)w, 22, Fade(fCouleurPilote(iNum), 0.16f));
        else if (iRow % 2 == 1) DrawRectangle((int)x, (int)y, (int)w, 22, Fade(C_TEXTE, 0.025f));

        snprintf(sBuf, sizeof(sBuf), "%02d", iPos);
        fTexte(g_policeTitre, sBuf, x + 8, y + 4, 15, (iPos <= 3) ? C_TEXTE : C_TEXTE_DOUX);
        DrawRectangle((int)x + 40, (int)y + 5, 3, 12,
                      bEquipe ? fCouleurPilote(iNum) : (bRival ? C_TEXTE_DOUX : C_LIGNE));
        fTexte(bEquipe ? g_policeGras : g_policeTexte, sNom, x + 54, y + 4, 13,
               (bEquipe || bRival) ? C_TEXTE : C_TEXTE_DOUX);
        if (bEquipe) fPastille(x + w - 60, y + 3, "EQUIPE", C_CYAN);
        snprintf(sBuf, sizeof(sBuf), "#%d", iNum);
        fTexteDroite(g_policeTexte, sBuf, x + w - 8, y + 4, 13, C_TEXTE_DOUX);
        idx++;
    }

    if (fBouton((Rectangle){rc.x + rc.width - 184, rc.y + rc.height - 52, 160, 36}, "Fermer",
                BTN_SECONDAIRE, 1, 1)) {
        g_app.modal = MODAL_AUCUN;
    }
}

static void fRenduModals(void)
{
    EtatCourse *pEtat = g_app.pEtat;

    if (g_app.modal == MODAL_AUCUN || pEtat == NULL) return;

    DrawRectangle(0, 0, WIN_LARGEUR, WIN_HAUTEUR, (Color){2, 8, 11, 190});

    if (g_app.modal == MODAL_STATS) {
        fModalStats(pEtat);
    } else if (g_app.modal == MODAL_PELOTON) {
        fModalPeloton(pEtat);
    } else if (g_app.modal == MODAL_PAUSE) {
        Rectangle rc = {420, 270, 440, 200};
        fCadreModal(rc, "Course en pause", "Doc Hudson attend vos instructions au muret.");
        if (fBouton((Rectangle){rc.x + 24, rc.y + rc.height - 64, rc.width - 48, 40}, "Reprendre la course",
                    BTN_PRIMAIRE, 1, 1)) {
            g_app.modal = MODAL_AUCUN;
        }
    } else if (g_app.modal == MODAL_QUITTER) {
        Rectangle rc = {400, 280, 480, 184};
        fCadreModal(rc, "Sauvegarder et quitter ?", NULL);
        fTexteMultiligne(g_policeTexte,
                         "Votre progression sera enregistree dans sauvegarde.bin. Vous pourrez reprendre depuis le menu principal.",
                         rc.x + 24, rc.y + 62, rc.width - 48, 13, 18, C_TEXTE_DOUX);
        if (fBouton((Rectangle){rc.x + 24, rc.y + rc.height - 64, 208, 40}, "Annuler",
                    BTN_SECONDAIRE, 1, 1)) {
            g_app.modal = MODAL_AUCUN;
        }
        if (fBouton((Rectangle){rc.x + rc.width - 232, rc.y + rc.height - 64, 208, 40}, "Oui, quitter",
                    BTN_DANGER, 1, 1)) {
            fSauvegarderPartie(pEtat, CHEMIN_SAVE_BIN);
            g_app.bQuitterDemande = 1;
        }
    }
}

/* ========================================================================== */
/* ===== Ecran 3 : Fin de course ===== */
/* ========================================================================== */

static void fRenduFin(void)
{
    static const OngletNav s_aOngletsFin[2] = {{"Resultats", 0}, {"Quitter le jeu", 4}};
    EtatCourse *pEtat = g_app.pEtat;
    int         iLeader, iMeilleurePos = NB_TOTAL_PILOTES, bVictoire, i, iClic;
    char        sBuf[96];

    if (pEtat == NULL) return;

    iLeader = fGetLeader(pEtat->coureurs);
    if (iLeader != -1) iMeilleurePos = pEtat->coureurs[iLeader].iPosition;
    bVictoire = (pEtat->iAbandonsCourse < NB_COUREURS && iMeilleurePos <= 3);

    snprintf(sBuf, sizeof(sBuf), "Drapeau a damier  -  Florida 500  -  Categorie %s", pEtat->difficulte.sNom);
    fEntetePage("Resultats", sBuf);

    if (fBoutonAction((Rectangle){X_DROITE, 12, W_DROITE, 56}, "Rejouer une course",
                      "Retour au menu principal", BTN_PRIMAIRE, 1)) {
        fLibererCourse(g_app.pEtat);
        g_app.pEtat = NULL;
        g_app.ecran = ECRAN_ACCUEIL;
        return;
    }

    /* --- Verdict --- */
    {
        Rectangle rc  = {X_GAUCHE, Y_CONTENU, 400, 624};
        Color     col = bVictoire ? C_CYAN : C_ROUGE;
        float     y;
        int       k, l;

        fPanneau(rc, NULL, "Bilan de l'ecurie");
        DrawRectangleGradientV((int)rc.x + 1, (int)rc.y + 1, (int)rc.width - 2, 240,
                               Fade(col, 0.22f), Fade(col, 0.0f));
        /* damier */
        for (k = 0; k < 8; k++) for (l = 0; l < 4; l++) {
            if ((k + l) % 2 == 0) DrawRectangle((int)(rc.x + 24 + k * 10), (int)(rc.y + 28 + l * 10), 10, 10, C_TEXTE);
        }
        DrawRectangleLines((int)rc.x + 24, (int)rc.y + 28, 80, 40, C_TEXTE);

        fTexte(g_policeGras, bVictoire ? "VICTOIRE" : "DEFAITE", rc.x + 24, rc.y + 92, 12, col);
        fTexte(g_policeTitre, bVictoire ? "Sur le podium" : "Hors du podium", rc.x + 24, rc.y + 108, 34, C_TEXTE);

        snprintf(sBuf, sizeof(sBuf), "P%02d", iMeilleurePos);
        fTexte(g_policeTitre, sBuf, rc.x + 24, rc.y + 152, 72, C_TEXTE);
        fTexte(g_policeTexte, "Meilleure position finale", rc.x + 24, rc.y + 226, 12, C_TEXTE_DOUX);

        y = rc.y + 264;
        snprintf(sBuf, sizeof(sBuf), "%d pts", pEtat->iScoreEquipe);
        fLigneTableau(rc.x + 24, y, rc.width - 48, "Score equipe", sBuf,
                      (pEtat->iScoreEquipe < 0) ? C_ROUGE : C_CYAN);
        y += 26;
        snprintf(sBuf, sizeof(sBuf), "%d / %d", pEtat->iAbandonsCourse, NB_COUREURS);
        fLigneTableau(rc.x + 24, y, rc.width - 48, "Abandons", sBuf,
                      (pEtat->iAbandonsCourse > 0) ? C_ROUGE : C_TEXTE);
        y += 26;
        snprintf(sBuf, sizeof(sBuf), "%d", pEtat->difficulte.iNbTours);
        fLigneTableau(rc.x + 24, y, rc.width - 48, "Tours courus", sBuf, C_TEXTE);
        y += 26;
        fLigneTableau(rc.x + 24, y, rc.width - 48, "Categorie", pEtat->difficulte.sNom, C_TEXTE);

        y += 48;
        fEnteteSection(rc.x + 24, y, rc.width - 48, "DOC HUDSON");
        y += 22;
        {
            const char *sCitation = bVictoire
                ? "\"Ka-Chow ! Vous avez dirige l'ecurie comme un vrai champion de la Piston Cup !\""
                : "\"Une course difficile forge les champions. Revenez plus forts au prochain depart !\"";
            float hCit = fTexteMultiligne(g_policeTexte, sCitation, rc.x + 38, y + 2, rc.width - 76, 14, 20, C_TEXTE);
            DrawRectangle((int)rc.x + 24, (int)y, 3, (int)hCit, col);
        }
    }

    /* --- Resultats par pilote --- */
    for (i = 0; i < NB_COUREURS; i++) {
        const Coureur *c  = &pEtat->coureurs[i];
        Rectangle      rc = {432 + i * 210.0f, Y_CONTENU, 202, 624};
        char           sPrenom[MAX_NOM], sNomFam[MAX_NOM];
        float          x  = rc.x + 14, w = rc.width - 28, y;

        fPanneau(rc, NULL, NULL);
        snprintf(sBuf, sizeof(sBuf), "P%02d", c->iPosition);
        fTexte(g_policeTitre, sBuf, x, rc.y + 12, 40, c->bAbandonne ? C_TEXTE_DOUX : C_TEXTE);
        snprintf(sBuf, sizeof(sBuf), "/ %d", NB_TOTAL_PILOTES);
        fTexteDroite(g_policeTexte, sBuf, x + w, rc.y + 28, 12, C_TEXTE_DOUX);

        fDessinerPortrait((Rectangle){rc.x + 1, rc.y + 64, rc.width - 2, 140}, c->iNumero, 1.45f);

        fSeparerNom(c->sNom, sPrenom, sNomFam, MAX_NOM);
        y = rc.y + 220;
        fTexte(g_policeTexte, sPrenom, x, y, 12, C_TEXTE_DOUX);
        fTexte(g_policeGras, TextToUpper(sNomFam), x, y + 16, 18, C_TEXTE);

        y += 56;
        fLigneTableau(x, y, w, "Pneus", TextFormat("%d%%", 100 - c->iUsure), C_TEXTE);
        fJauge(x, y + 24, w, 100 - c->iUsure);
        y += 40;
        fLigneTableau(x, y, w, "Carburant", TextFormat("%d%%", c->iCarburant), C_TEXTE);
        fJauge(x, y + 24, w, c->iCarburant);
        y += 40;
        fLigneTableau(x, y, w, "Mental", fNomEtatMental(c->etatMental),
                      (c->etatMental == MENTAL_OK) ? C_TEXTE : C_ORANGE);

        y += 48;
        fEnteteSection(x, y, w, "PROFIL");
        y += 24;
        {
            static const char *s_aLabelsFin[4] = {"Vitesse", "Endurance", "Technique", "Mental"};
            int k;
            for (k = 0; k < 4; k++) {
                int v = fStatParCle(c, k);
                fTexte(g_policeTexte, s_aLabelsFin[k], x, y, 12, C_TEXTE_DOUX);
                fTexteDroite(g_policeTitre, TextFormat("%d", v), x + w, y - 2, 16, C_TEXTE);
                DrawRectangle((int)x, (int)y + 20, (int)w, 3, C_LIGNE_DOUCE);
                DrawRectangle((int)x, (int)y + 20, (int)(w * v / STAT_MAX), 3, fCouleurPilote(c->iNumero));
                y += 36;
            }
        }

        {
            float yPied = rc.y + rc.height - H_PIED;
            DrawRectangle((int)rc.x + 1, (int)yPied, (int)rc.width - 2, 1, C_LIGNE_DOUCE);
            DrawRectangle((int)x, (int)yPied + 9, 3, 10, fCouleurPilote(c->iNumero));
            snprintf(sBuf, sizeof(sBuf), "Voiture %d", c->iNumero);
            fTexte(g_policeTexte, sBuf, x + 9, yPied + 8, 11, C_TEXTE_DOUX);
            if (c->bAbandonne)          fPastille(x + w, yPied + 6, "ABANDON", C_ROUGE);
            else if (c->iPosition <= 3) fPastille(x + w, yPied + 6, "PODIUM", C_CYAN);
            else                        fPastille(x + w, yPied + 6, "ARRIVEE", C_VERT);
        }
    }

    iClic = fBarreNavigation(s_aOngletsFin, 2, 0, "Course terminee  -  sauvegarde enregistree");
    if (iClic == 1) g_app.bQuitterDemande = 1;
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
    InitWindow(WIN_LARGEUR, WIN_HAUTEUR, TITRE_FENETRE);
    SetTargetFPS(60);
    fChargerPolices();
    fChargerDecor();

    while (!WindowShouldClose() && !g_app.bQuitterDemande) {
        float dt = GetFrameTime();
        g_app.fTempsCourse += dt;
        if (g_app.fFlashTimer > 0.0f)     g_app.fFlashTimer -= dt;
        if (g_app.fTransitionTour > 0.0f) g_app.fTransitionTour -= dt;
        g_app.bCurseurMain = 0;

        BeginDrawing();
        fDessinerFond();

        if (g_app.ecran == ECRAN_ACCUEIL)      fRenduAccueil();
        else if (g_app.ecran == ECRAN_COURSE)  fRenduCourse();
        else if (g_app.ecran == ECRAN_FIN)     fRenduFin();

        fRenduModals();

        EndDrawing();
        SetMouseCursor(g_app.bCurseurMain ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    }

    if (g_app.pEtat != NULL) {
        fLibererCourse(g_app.pEtat);
        g_app.pEtat = NULL;
    }
    fFermerLogger();
    fLibererDecor();
    fLibererPolices();
    CloseWindow();

    return 0;
}
