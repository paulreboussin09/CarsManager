/**
 * @file difficulte.c
 * @brief Implementation du module de gestion des niveaux de difficulte.
 */

#include "difficulte.h"
#include "stringManager.h"
#include <string.h>

Difficulte fCreerDifficulte(NiveauDifficulte niveau)
{
    Difficulte diff;

    diff.niveau = niveau;

    switch (niveau) {
        case DIFFICULTE_ROOKIE:
            diff.iNbTours      = TOURS_ROOKIE;
            diff.fMultiEffet   = MULTI_ROOKIE;
            diff.iFreqAccident = FREQ_ROOKIE;
            diff.iBonusSeuil   = BONUS_SEUIL_ROOKIE;
            fCopyString(diff.sNom, "Rookie");
            fCopyString(diff.sDescription,
                "5 tours - Depart P5-P15, malus attenues, 1-2 appels/tour.");
            break;

        case DIFFICULTE_PRO:
            diff.iNbTours      = TOURS_PRO;
            diff.fMultiEffet   = MULTI_PRO;
            diff.iFreqAccident = FREQ_PRO;
            diff.iBonusSeuil   = BONUS_SEUIL_PRO;
            fCopyString(diff.sNom, "Pro");
            fCopyString(diff.sDescription,
                "10 tours - Depart P12-P28, peloton dense, double appels.");
            break;

        case DIFFICULTE_LEGEND:
            diff.iNbTours      = TOURS_LEGEND;
            diff.fMultiEffet   = MULTI_LEGEND;
            diff.iFreqAccident = FREQ_LEGEND;
            diff.iBonusSeuil   = BONUS_SEUIL_LEGEND;
            fCopyString(diff.sNom, "Legend");
            fCopyString(diff.sDescription,
                "12 tours - Depart P25-P41, incidents severes et malus x1.5.");
            break;

        default:
            diff.iNbTours      = TOURS_PRO;
            diff.fMultiEffet   = MULTI_PRO;
            diff.iFreqAccident = FREQ_PRO;
            diff.iBonusSeuil   = BONUS_SEUIL_PRO;
            fCopyString(diff.sNom, "Pro");
            fCopyString(diff.sDescription, "Mode Pro (defaut).");
            break;
    }

    return diff;
}

const char *fNomDifficulte(NiveauDifficulte niveau)
{
    switch (niveau) {
        case DIFFICULTE_ROOKIE: return "Rookie";
        case DIFFICULTE_PRO:    return "Pro";
        case DIFFICULTE_LEGEND: return "Legend";
        default:                return "Inconnu";
    }
}
