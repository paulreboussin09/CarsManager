/**
 * @file fileManager.c
 * @brief Implementation du module de gestion des fichiers.
 */

#include "fileManager.h"
#include <stdio.h>

/* ===== Fichiers texte ===== */

FILE *fOuvrirFichierLecture(const char *sPath)
{
    if (sPath == NULL) return NULL;
    return fopen(sPath, "r");
}

FILE *fOuvrirFichierEcriture(const char *sPath)
{
    if (sPath == NULL) return NULL;
    return fopen(sPath, "w");
}

FILE *fOuvrirFichierAjout(const char *sPath)
{
    if (sPath == NULL) return NULL;
    return fopen(sPath, "a");
}

void fFermerFichier(FILE *pFichier)
{
    if (pFichier != NULL) {
        fclose(pFichier);
    }
}

int fEcrireLigne(FILE *pFichier, const char *sLigne)
{
    if (pFichier == NULL || sLigne == NULL) return 0;
    if (fputs(sLigne, pFichier) == EOF) return 0;
    if (fputs("\n", pFichier) == EOF) return 0;
    return 1;
}

int fLireLigne(FILE *pFichier, char *sBuffer, int iSize)
{
    if (pFichier == NULL || sBuffer == NULL || iSize <= 0) return 0;
    if (fgets(sBuffer, iSize, pFichier) == NULL) return 0;
    return 1;
}

/* ===== Fichiers binaires ===== */

FILE *fOuvrirBinaireLecture(const char *sPath)
{
    if (sPath == NULL) return NULL;
    return fopen(sPath, "rb");
}

FILE *fOuvrirBinaireEcriture(const char *sPath)
{
    if (sPath == NULL) return NULL;
    return fopen(sPath, "wb");
}

int fFichierExiste(const char *sPath)
{
    FILE *pF;
    if (sPath == NULL) return 0;
    pF = fopen(sPath, "r");
    if (pF == NULL) return 0;
    fclose(pF);
    return 1;
}
