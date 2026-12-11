/**
 * @file evenements.c
 * @brief Implementation du module evenements (tableau dynamique malloc/realloc).
 */

#include "evenements.h"
#include "stringManager.h"
#include <stdlib.h>  /* malloc, realloc, free, rand */

/* ===== Donnees des evenements par type ===== */

static const char *s_aNomTypes[NB_TYPES_EVENEMENTS] = {
    "PIT STOP - Pneus (Guido)",
    "PIT STOP - Carburant (Flo)",
    "DRAPEAU ROUGE / Safety Car",
    "Opportunite de depassement",
    "Averse soudaine sur la piste",
    "Duel agressif vs Chick Hicks #86",
    "Alerte mecanique moteur",
    "Strategie d'equipe (Drafting Duo)"
};

static const char *s_aStatsCles[NB_TYPES_EVENEMENTS] = {
    "technique",   /* PIT_PNEU    */
    "endurance",   /* PIT_CARBU   */
    "mental",      /* DRAPEAU     */
    "vitesse",     /* DEPASSEMENT */
    "technique",   /* METEO       */
    "mental",      /* ACCROCHAGE  */
    "endurance",   /* MECANIQUE   */
    "vitesse"      /* STRATEGIE   */
};

static const int s_aDureeMissions[NB_TYPES_EVENEMENTS] = {
    1,  /* PIT_PNEU    */
    1,  /* PIT_CARBU   */
    0,  /* DRAPEAU     */
    0,  /* DEPASSEMENT */
    0,  /* METEO       */
    1,  /* ACCROCHAGE  */
    2,  /* MECANIQUE   */
    1   /* STRATEGIE   */
};

/* Places gagnees/perdues dans le peloton de 43 voitures */
static const int s_aBonusPlaces[NB_TYPES_EVENEMENTS] = {
    4,  /* PIT_PNEU    */
    3,  /* PIT_CARBU   */
    5,  /* DRAPEAU     (pit stop gratuit sous safety car !) */
    6,  /* DEPASSEMENT */
    4,  /* METEO       */
    5,  /* ACCROCHAGE  */
    2,  /* MECANIQUE   */
    7   /* STRATEGIE   */
};

static const int s_aMalusPlaces[NB_TYPES_EVENEMENTS] = {
    8,  /* PIT_PNEU    */
    6,  /* PIT_CARBU   */
    7,  /* DRAPEAU     */
    3,  /* DEPASSEMENT */
    5,  /* METEO       */
    8,  /* ACCROCHAGE  */
    10, /* MECANIQUE   */
    4   /* STRATEGIE   */
};

static const char *s_aDescriptions[NB_TYPES_EVENEMENTS] = {
    "Vibrations sur le train avant ! Guido est pret avec les pistolets.\n"
    "   Un arret reussi vous fait ressortir devant le trafic.",

    "La jauge clignote ! Flo attend a la pompe dans les stands.\n"
    "   Gerez l'entree aux stands sans perdre le peloton.",

    "DRAPEAU ROUGE ! Un carambolage bloque le virage 3.\n"
    "   Tout le peloton ralentit : occasion en or de gerer la crise (Duo possible) !",

    "Une fenetre d'aspiration s'ouvre derriere Jackson Storm #20 !\n"
    "   Qui lancez-vous a l'attaque pour remonter le peloton ?",

    "Une averse s'abat sur le Florida Speedway ! L'asphalte devient piegeux.\n"
    "   Il faut un pilote chirurgical pour doubler sous la pluie.",

    "Chick Hicks #86 ferme la porte violemment et cherche le contact !\n"
    "   Qui garde son sang-froid pour eviter le mur et le passer ?",

    "Surchauffe moteur signalee a la radio ! Fumee legere a l'echappement.\n"
    "   Il faut menager la mecanique et reparer d'urgence.",

    "Doc Hudson propose une manoeuvre d'aspiration coordonnee (Duo possible) !\n"
    "   Associer deux coequipiers peut faire gagner gros... ou creer des etincelles."
};

/* ===== Implementation ===== */

ListeEvenements *fCreerListeEvenements(int iCapaciteInitiale)
{
    ListeEvenements *pListe;

    if (iCapaciteInitiale <= 0) iCapaciteInitiale = CAPACITE_INITIALE_EVTS;

    pListe = (ListeEvenements *)malloc(sizeof(ListeEvenements));
    if (pListe == NULL) return NULL;

    pListe->pEvenements = (Evenement *)malloc(iCapaciteInitiale * sizeof(Evenement));
    if (pListe->pEvenements == NULL) {
        free(pListe);
        return NULL;
    }

    pListe->iNb       = 0;
    pListe->iCapacite = iCapaciteInitiale;

    return pListe;
}

int fAjouterEvenement(ListeEvenements *pListe, Evenement evt)
{
    Evenement *pNouveau;

    if (pListe == NULL) return 0;

    if (pListe->iNb >= pListe->iCapacite) {
        int iNouvelleCapacite = pListe->iCapacite * 2;

        pNouveau = (Evenement *)realloc(pListe->pEvenements,
                                        iNouvelleCapacite * sizeof(Evenement));
        if (pNouveau == NULL) return 0;

        pListe->pEvenements = pNouveau;
        pListe->iCapacite   = iNouvelleCapacite;
    }

    pListe->pEvenements[pListe->iNb] = evt;
    pListe->iNb++;

    return 1;
}

Evenement fGenererEvenement(int iTour, int iFreqSevere, int bSecondaire)
{
    Evenement     evt;
    TypeEvenement type;
    int           iDiff;

    if (iFreqSevere >= 4 && (rand() % 5) < 2) {
        int iPick = rand() % 3;
        type = (iPick == 0) ? EVT_DRAPEAU_ROUGE :
               (iPick == 1) ? EVT_ACCROCHAGE : EVT_MECANIQUE;
    } else {
        type = (TypeEvenement)(rand() % NB_TYPES_EVENEMENTS);
    }

    /* Difficulte progressive : 2 a 5 */
    iDiff = 2 + (iTour / 3);
    if (bSecondaire && iDiff > 2) iDiff--;
    if (iDiff > 5) iDiff = 5;

    evt.type           = type;
    evt.iTour          = iTour;
    evt.bResolu        = 0;
    evt.bEstSecondaire = bSecondaire;
    evt.bAutoriseDuo   = (type == EVT_DRAPEAU_ROUGE || type == EVT_STRATEGIE) ? 1 : 0;
    evt.iDifficulte    = iDiff;
    evt.iDureeMission  = s_aDureeMissions[type];
    evt.iBonusPlaces   = s_aBonusPlaces[type];
    evt.iMalusPlaces   = s_aMalusPlaces[type];

    fCopyString(evt.sDescription, s_aDescriptions[type]);
    fCopyString(evt.sStatCle,     s_aStatsCles[type]);

    return evt;
}

void fGenererCourse(ListeEvenements *pListe, int iNbTours, int iFreqSevere)
{
    int i;

    if (pListe == NULL || iNbTours <= 0) return;

    for (i = 0; i < iNbTours; i++) {
        /* Appel principal du tour */
        fAjouterEvenement(pListe, fGenererEvenement(i + 1, iFreqSevere, 0));

        /* Appels multiples facon Dispatch : 1 tour sur 2 en Pro/Legend, tour 3 en Rookie */
        if ((iFreqSevere >= 3 && (i % 2 == 1)) ||
            (iFreqSevere < 3 && i == 2)) {
            fAjouterEvenement(pListe, fGenererEvenement(i + 1, iFreqSevere, 1));
        }
    }
}

void fLibererListeEvenements(ListeEvenements *pListe)
{
    if (pListe == NULL) return;
    if (pListe->pEvenements != NULL) {
        free(pListe->pEvenements);
        pListe->pEvenements = NULL;
    }
    free(pListe);
}

const char *fNomTypeEvenement(TypeEvenement type)
{
    if (type < 0 || type >= NB_TYPES_EVENEMENTS) return "Evenement inconnu";
    return s_aNomTypes[type];
}

const char *fStatCleEvenement(TypeEvenement type)
{
    if (type < 0 || type >= NB_TYPES_EVENEMENTS) return "vitesse";
    return s_aStatsCles[type];
}

const char *fNomApproche(ApprocheTactique approche)
{
    switch (approche) {
        case APPROCHE_PRUDENT:   return "Prudent";
        case APPROCHE_EQUILIBRE: return "Equilibre";
        case APPROCHE_AGRESSIF:  return "Agressif (Ka-Chow!)";
        default:                 return "Equilibre";
    }
}
