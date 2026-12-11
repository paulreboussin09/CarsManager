/**
 * @file logger.h
 * @brief Module de journalisation des evenements de jeu.
 *
 * Gere l'ecriture des logs dans le fichier historique de la course
 * ainsi que l'affichage de messages de debug en mode developpeur.
 */

#ifndef LOGGER_H
#define LOGGER_H

/* ===== Niveaux de log (macros preprocesseur) ===== */
#define LOG_NIVEAU_INFO    0  /**< Information generale */
#define LOG_NIVEAU_ACTION  1  /**< Action du joueur     */
#define LOG_NIVEAU_RESULTAT 2 /**< Resultat d'un evenement */
#define LOG_NIVEAU_ERREUR  3  /**< Erreur ou anomalie   */

/** Chemin du fichier log de la course en cours */
#define CHEMIN_LOG "data/historique.txt"

/** Activer (1) ou desactiver (0) les logs de debug console */
#define LOG_DEBUG_ACTIF 0

/* ===== API ===== */

/**
 * @brief Initialise le fichier de log (cree ou ecrase).
 * @return 1 si succes, 0 si erreur.
 */
int fInitLogger(void);

/**
 * @brief Ecrit un message dans le fichier de log avec horodatage.
 * @param iNiveau  Niveau du log (LOG_NIVEAU_*).
 * @param sMessage Message a journaliser.
 */
void fLog(int iNiveau, const char *sMessage);

/**
 * @brief Ecrit un separateur de tour dans le log.
 * @param iTour Numero du tour.
 */
void fLogTour(int iTour);

/**
 * @brief Ferme proprement le logger.
 */
void fFermerLogger(void);

#endif /* LOGGER_H */
