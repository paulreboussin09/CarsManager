/**
 * @file ui.h
 * @brief Module d'interface utilisateur (fputs/fgets UNIQUEMENT + couleurs ANSI).
 *
 * IMPORTANT : Ce module n'utilise JAMAIS printf ni scanf.
 * Tout affichage passe par fputs(texte, stdout).
 * Toute saisie passe par fgets(buffer, taille, stdin).
 */

#ifndef UI_H
#define UI_H

#include "course.h"

/* ===== Macros couleurs ANSI (preprocesseur) ===== */
#define COL_RESET    "\033[0m"
#define COL_GRAS     "\033[1m"
#define COL_ROUGE    "\033[31m"
#define COL_VERT     "\033[32m"
#define COL_JAUNE    "\033[33m"
#define COL_BLEU     "\033[34m"
#define COL_MAGENTA  "\033[35m"
#define COL_CYAN     "\033[36m"
#define COL_GRIS     "\033[90m"
#define COL_ROUGE_VIF "\033[91m"
#define COL_OR       "\033[93m"

/* ===== Constantes UI ===== */
#define LARGEUR_MENU   64  /**< Largeur des cadres en caracteres */
#define TAILLE_SAISIE  16  /**< Taille buffer saisie utilisateur */

/* ===== Helpers d'affichage (fputs uniquement) ===== */

void fAfficherLigne(const char *sTexte);
void fAfficherInt(int iValeur);
void fAfficherBordure(char cCarac, const char *sCouleur);

/* ===== Ecrans principaux ===== */

void fAfficherBanniere(void);
void fAfficherIntro(void);
int  fAfficherMenuDifficulte(void);
void fAfficherEtatEquipe(const EtatCourse *pEtat);
void fAfficherEvenement(const Evenement *pEvt, int iTour, int iNbTours);
void fAfficherCoureursDispo(const EtatCourse *pEtat, const Evenement *pEvt);
void fAfficherResultatAction(const Coureur *pCoureur,
                              const Evenement *pEvt,
                              int iResultat);
void fAfficherClassementFinal(const EtatCourse *pEtat);
void fAfficherCinematiqueFinale(const EtatCourse *pEtat);

/* ===== Menu in-game (accessible en cours de jeu) ===== */

int  fGererMenuInGame(EtatCourse *pEtat);
void fAfficherStatsCoureurs(const EtatCourse *pEtat);
void fAfficherEvenementsActifs(const EtatCourse *pEtat);
void fAfficherPelotonComplet(const EtatCourse *pEtat);

/* ===== Saisie utilisateur ===== */

int              fDemanderChoixCoureur(EtatCourse *pEtat);
int              fDemanderChoixSoutien(EtatCourse *pEtat, int iIdxPrincipal);
ApprocheTactique fDemanderApproche(void);
int              fDemanderConfirmation(const char *sMessage);
int              fGererFinPartie(const EtatCourse *pEtat);
void             fAttendreTouche(void);
void             fNettoyerBuffer(void);

#endif /* UI_H */
