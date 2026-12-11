/**
 * @file sauvegarde.h
 * @brief Module de sauvegarde et chargement de partie (binaire + texte).
 *
 * Critere obligatoire : manipulation de fichiers texte ET binaire.
 * - Fichier binaire (.bin) : etat complet de la course (fread/fwrite).
 * - Fichier texte (.txt)   : log lisible de la course (fputs/fgets).
 */

#ifndef SAUVEGARDE_H
#define SAUVEGARDE_H

#include "course.h"

/* ===== Chemins de fichiers ===== */
#define CHEMIN_SAVE_BIN   "data/sauvegarde.bin"  /**< Sauvegarde binaire   */
#define CHEMIN_HISTORIQUE "data/historique.txt"   /**< Log textuel lisible  */

/* ===== API binaire ===== */

/**
 * @brief Sauvegarde l'etat complet de la course en binaire (fwrite).
 * @param pEtat   Etat a sauvegarder.
 * @param sChemin Chemin du fichier de sauvegarde.
 * @return 1 si succes, 0 si erreur.
 */
int fSauvegarderPartie(const EtatCourse *pEtat, const char *sChemin);

/**
 * @brief Charge un etat de course depuis un fichier binaire (fread).
 * @param pEtat   Etat a remplir.
 * @param sChemin Chemin du fichier de sauvegarde.
 * @return 1 si succes, 0 si erreur.
 */
int fChargerPartie(EtatCourse *pEtat, const char *sChemin);

/* ===== API texte ===== */

/**
 * @brief Ecrit l'entete de la course dans l'historique texte.
 * @param pEtat Etat initial de la course.
 */
void fEcrireEnteteHistorique(const EtatCourse *pEtat);

/**
 * @brief Ecrit le resultat d'un evenement dans l'historique texte.
 * @param pEvt        Evenement resolu.
 * @param pCoureur    Coureur ayant agi.
 * @param iResultat   RESULTAT_SUCCES / PARTIEL / ECHEC.
 * @param iTour       Numero du tour.
 */
void fEcrireEvenementHistorique(const Evenement *pEvt,
                                const Coureur   *pCoureur,
                                int              iResultat,
                                int              iTour);

/**
 * @brief Ecrit le classement final dans l'historique texte.
 * @param pEtat Etat final de la course.
 */
void fEcrireResultatFinal(const EtatCourse *pEtat);

#endif /* SAUVEGARDE_H */
