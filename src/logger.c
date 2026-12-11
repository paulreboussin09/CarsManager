/**
 * @file logger.c
 * @brief Implementation du module de journalisation.
 *
 * Utilise fprintf (autorise pour les modules de base) pour ecrire dans
 * le fichier log. L'affichage console reste via fputs.
 */

#include "logger.h"
#include "fileManager.h"
#include <stdio.h>
#include <time.h>

/** Fichier de log global (ouvert pendant toute la partie) */
static FILE *g_pFichierLog = NULL;

/** Noms des niveaux de log */
static const char *s_aNiveaux[] = {
    "[INFO]   ",
    "[ACTION] ",
    "[RESULT] ",
    "[ERREUR] "
};

int fInitLogger(void)
{
    g_pFichierLog = fOuvrirFichierEcriture(CHEMIN_LOG);
    if (g_pFichierLog == NULL) return 0;

    fputs("==============================================\n", g_pFichierLog);
    fputs("   PISTON CUP - Journal de Course\n", g_pFichierLog);
    fputs("==============================================\n", g_pFichierLog);
    fflush(g_pFichierLog);
    return 1;
}

void fLog(int iNiveau, const char *sMessage)
{
    const char *sNiveau;

    if (g_pFichierLog == NULL || sMessage == NULL) return;
    if (iNiveau < 0 || iNiveau > LOG_NIVEAU_ERREUR) iNiveau = LOG_NIVEAU_INFO;

    sNiveau = s_aNiveaux[iNiveau];

    fputs(sNiveau, g_pFichierLog);
    fputs(sMessage, g_pFichierLog);
    fputs("\n", g_pFichierLog);
    fflush(g_pFichierLog);

    /* Affichage console debug si actif */
#if LOG_DEBUG_ACTIF
    fputs(sNiveau, stderr);
    fputs(sMessage, stderr);
    fputs("\n", stderr);
#endif
}

void fLogTour(int iTour)
{
    char sBuf[64];
    if (g_pFichierLog == NULL) return;

    fputs("\n------------------------------------------\n", g_pFichierLog);
    sprintf(sBuf, "   TOUR %d", iTour);
    fputs(sBuf, g_pFichierLog);
    fputs("\n------------------------------------------\n", g_pFichierLog);
    fflush(g_pFichierLog);
}

void fFermerLogger(void)
{
    if (g_pFichierLog != NULL) {
        fputs("\n==============================================\n", g_pFichierLog);
        fputs("   Fin de la course.\n", g_pFichierLog);
        fputs("==============================================\n", g_pFichierLog);
        fFermerFichier(g_pFichierLog);
        g_pFichierLog = NULL;
    }
}
