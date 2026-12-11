/**
 * @file coureurs.c
 * @brief Implementation de la gestion des 4 coureurs et du peloton de 43 voitures.
 */

#include "coureurs.h"
#include "stringManager.h"
#include <stddef.h>
#include <stdlib.h>  /* rand */
#include <stdio.h>   /* sprintf */

/* ===== Donnees initiales de l'ecurie Radiator Springs ===== */

/** Stats initiales : {vitesse, endurance, technique, mental} */
static const Stats s_aStatsInit[NB_COUREURS] = {
    {9, 7, 8, 7},   /* Flash McQueen       #95 */
    {8, 9, 8, 9},   /* Lewis Hamilton      #44 */
    {10, 5, 6, 6},  /* Francesco Bernoulli #27 */
    {7, 8, 10, 8}   /* Cruz Ramirez        #51 */
};

static const char *s_aNoms[NB_COUREURS] = {
    "Flash McQueen",
    "Lewis Hamilton",
    "Francesco Bernoulli",
    "Cruz Ramirez"
};

static const int s_aNumeros[NB_COUREURS] = {95, 44, 27, 51};

static const char *s_aDefauts[NB_COUREURS] = {
    "Impulsif : usure pneus x2 en mode Agressif",
    "Polyvalent : +2 sous la pluie, -1 sur piste seche",
    "Fragile : risque panne moteur si endurance sollicitee",
    "Perfectionniste : -2 mental face a Chick Hicks"
};

/* Positions de depart fixes selon la difficulte (sur 43 voitures) */
static const int s_aPosDepart[3][NB_COUREURS] = {
    { 5,  8, 12, 15}, /* ROOKIE : haut de grille     */
    {12, 16, 22, 28}, /* PRO    : milieu de peloton  */
    {25, 30, 36, 41}  /* LEGEND : fond de grille     */
};

/* Rivaux celebres de Cars (les premiers sur la grille) */
typedef struct {
    const char *sNom;
    int         iNumero;
    int         iNiveau;
} RivalDef;

static const RivalDef s_aRivauxCelebres[] = {
    {"Strip 'The King'",  43, 10},
    {"Jackson Storm",     20, 10},
    {"Chick Hicks",       86,  9},
    {"Cal Weathers",      42,  8},
    {"Bobby Swift",       19,  8},
    {"Brick Yardley",     24,  7},
    {"Claude Scruggs",    52,  7},
    {"Aiken Axler",       28,  7},
    {"Winford Rutherford",64,  6},
    {"Darrell Cartrip",   17,  6},
    {"Todd Marcus",      123,  6},
    {"Murray Clutchburn", 92,  6},
    {"Ruby Oaks",         51,  5},
    {"Manny Flywheel",    68,  5},
    {"Crusty Rotor",      76,  5}
};

#define NB_RIVAUX_CELEBRES (int)(sizeof(s_aRivauxCelebres) / sizeof(s_aRivauxCelebres[0]))

void fInitialiserPeloton(Coureur coureurs[NB_COUREURS],
                         ConcurrentIA adversaires[NB_ADVERSAIRES],
                         NiveauDifficulte niveau)
{
    int i;
    int iDiffIdx = (int)niveau;
    int iUsed[NB_TOTAL_PILOTES + 1];
    int iPosLibre = 1;

    if (iDiffIdx < 0 || iDiffIdx > 2) iDiffIdx = 1;

    for (i = 0; i <= NB_TOTAL_PILOTES; i++) {
        iUsed[i] = 0;
    }

    /* 1. Initialiser nos 4 voitures avec leurs positions de depart fixes */
    for (i = 0; i < NB_COUREURS; i++) {
        fCopyString(coureurs[i].sNom, s_aNoms[i]);
        coureurs[i].iNumero               = s_aNumeros[i];
        coureurs[i].stats                 = s_aStatsInit[i];
        coureurs[i].iPosition             = s_aPosDepart[iDiffIdx][i];
        coureurs[i].iUsure                = 0;
        coureurs[i].iCarburant            = CARBU_MAX;
        coureurs[i].bDisponible           = 1;
        coureurs[i].iToursMissionRestants = 0;
        coureurs[i].bAbandonne            = 0;
        coureurs[i].etatMental            = MENTAL_OK;
        fCopyString(coureurs[i].sMission, "-");
        fCopyString(coureurs[i].sDefaut, s_aDefauts[i]);

        iUsed[coureurs[i].iPosition] = 1;
    }

    /* 2. Initialiser les 39 adversaires sur les places restantes (1..43) */
    for (i = 0; i < NB_ADVERSAIRES; i++) {
        while (iPosLibre <= NB_TOTAL_PILOTES && iUsed[iPosLibre]) {
            iPosLibre++;
        }

        if (i < NB_RIVAUX_CELEBRES) {
            fCopyString(adversaires[i].sNom, s_aRivauxCelebres[i].sNom);
            adversaires[i].iNumero         = s_aRivauxCelebres[i].iNumero;
            adversaires[i].iNiveau         = s_aRivauxCelebres[i].iNiveau;
            adversaires[i].bRivalPrincipal = 1;
        } else {
            sprintf(adversaires[i].sNom, "Pilote Piston #%d", i + 10);
            adversaires[i].iNumero         = i + 100;
            adversaires[i].iNiveau         = 3 + (i % 4);
            adversaires[i].bRivalPrincipal = 0;
        }

        adversaires[i].iPosition = iPosLibre;
        iUsed[iPosLibre] = 1;
    }
}

/* Helper : echange les positions de la voiture occupant posA et posB */
static void fEchangerPositions(Coureur coureurs[NB_COUREURS],
                               ConcurrentIA adversaires[NB_ADVERSAIRES],
                               int posA, int posB)
{
    int i;
    int idxCoureurA = -1, idxCoureurB = -1;
    int idxAdvA     = -1, idxAdvB     = -1;

    if (posA == posB || posA < 1 || posB < 1 ||
        posA > NB_TOTAL_PILOTES || posB > NB_TOTAL_PILOTES) {
        return;
    }

    for (i = 0; i < NB_COUREURS; i++) {
        if (coureurs[i].iPosition == posA) idxCoureurA = i;
        if (coureurs[i].iPosition == posB) idxCoureurB = i;
    }
    for (i = 0; i < NB_ADVERSAIRES; i++) {
        if (adversaires[i].iPosition == posA) idxAdvA = i;
        if (adversaires[i].iPosition == posB) idxAdvB = i;
    }

    if (idxCoureurA != -1) coureurs[idxCoureurA].iPosition = posB;
    else if (idxAdvA != -1) adversaires[idxAdvA].iPosition = posB;

    if (idxCoureurB != -1) coureurs[idxCoureurB].iPosition = posA;
    else if (idxAdvB != -1) adversaires[idxAdvB].iPosition = posA;
}

void fDeplacerDansPeloton(Coureur coureurs[NB_COUREURS],
                          ConcurrentIA adversaires[NB_ADVERSAIRES],
                          int iIdxCoureur,
                          int iDelta)
{
    int iStep;
    int iPas;

    if (iIdxCoureur < 0 || iIdxCoureur >= NB_COUREURS) return;
    if (coureurs[iIdxCoureur].bAbandonne || iDelta == 0) return;

    iPas = (iDelta < 0) ? -1 : 1;
    iStep = (iDelta < 0) ? -iDelta : iDelta;

    while (iStep > 0) {
        int iPosActuelle = coureurs[iIdxCoureur].iPosition;
        int iPosCible    = iPosActuelle + iPas;

        if (iPosCible < 1 || iPosCible > NB_TOTAL_PILOTES) {
            break;
        }
        fEchangerPositions(coureurs, adversaires, iPosActuelle, iPosCible);
        iStep--;
    }
}

void fSimulerTourPeloton(Coureur coureurs[NB_COUREURS],
                         ConcurrentIA adversaires[NB_ADVERSAIRES])
{
    int i;
    /* Quelques depassements naturels entre adversaires IA a chaque tour */
    for (i = 0; i < 6; i++) {
        int iAdv = rand() % NB_ADVERSAIRES;
        int iPos = adversaires[iAdv].iPosition;
        int iCible;

        /* Les rivaux principaux ont plus de chance de monter */
        if (adversaires[iAdv].bRivalPrincipal && (rand() % 10) < 6) {
            iCible = iPos - 1;
        } else {
            iCible = iPos + ((rand() % 2 == 0) ? -1 : 1);
        }

        if (iCible >= 1 && iCible <= NB_TOTAL_PILOTES) {
            int j;
            int bEstNotreVoiture = 0;
            for (j = 0; j < NB_COUREURS; j++) {
                if (coureurs[j].iPosition == iCible) {
                    bEstNotreVoiture = 1;
                    break;
                }
            }
            if (!bEstNotreVoiture) {
                fEchangerPositions(coureurs, adversaires, iPos, iCible);
            }
        }
    }
}

void fEnregistrerClassement(Classement *classement,
                            Coureur coureurs[NB_COUREURS])
{
    int i;
    int iTour;

    if (classement == NULL || coureurs == NULL) return;
    iTour = classement->iTourActuel;
    if (iTour < 0 || iTour >= MAX_TOURS) return;

    for (i = 0; i < NB_COUREURS; i++) {
        classement->iClassement[iTour][i] = coureurs[i].iPosition;
    }

    classement->iTourActuel++;
}

void fMettreAJourDisponibilites(Coureur coureurs[NB_COUREURS])
{
    int i;

    for (i = 0; i < NB_COUREURS; i++) {
        if (!coureurs[i].bDisponible && !coureurs[i].bAbandonne) {
            coureurs[i].iToursMissionRestants--;
            if (coureurs[i].iToursMissionRestants <= 0) {
                coureurs[i].bDisponible           = 1;
                coureurs[i].iToursMissionRestants = 0;
                fCopyString(coureurs[i].sMission, "-");
            }
        }
    }
}

int fGetLeader(const Coureur coureurs[NB_COUREURS])
{
    int i;
    int iLeader = -1;

    for (i = 0; i < NB_COUREURS; i++) {
        if (!coureurs[i].bAbandonne) {
            if (iLeader == -1 ||
                coureurs[i].iPosition < coureurs[iLeader].iPosition) {
                iLeader = i;
            }
        }
    }
    return iLeader;
}

const char *fNomEtatMental(EtatMental etat)
{
    switch (etat) {
        case MENTAL_OK:         return "OK";
        case MENTAL_PRESSION:   return "SOUS PRESSION";
        case MENTAL_SURCHAUFFE: return "SURCHAUFFE";
        default:                return "OK";
    }
}
