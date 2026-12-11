/**
 * @file stringManager.c
 * @brief Implementation du module de gestion des chaines de caracteres.
 *
 * Contient les fonctions TP + les 4 nouvelles fonctions avec malloc.
 */

#include "stringManager.h"
#include <stdlib.h>  /* malloc, free */
#include <string.h>  /* strlen, strcpy, strncpy */

/* ========================================================
 *  Fonctions issues des TP (re-implementees sans stdlib)
 * ======================================================== */

int fGetLength(const char *str)
{
    int iLen = 0;
    if (str == NULL) return 0;
    while (str[iLen] != '\0') {
        iLen++;
    }
    return iLen;
}

void fCopyString(char *dest, const char *src)
{
    int i = 0;
    if (dest == NULL || src == NULL) return;
    while (src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

int fCompareString(const char *s1, const char *s2)
{
    int i = 0;
    if (s1 == NULL || s2 == NULL) return -1;
    while (s1[i] != '\0' && s2[i] != '\0') {
        if (s1[i] != s2[i]) {
            return (unsigned char)s1[i] - (unsigned char)s2[i];
        }
        i++;
    }
    return (unsigned char)s1[i] - (unsigned char)s2[i];
}

void fToUpperCase(char *str)
{
    int i = 0;
    if (str == NULL) return;
    while (str[i] != '\0') {
        if (str[i] >= 'a' && str[i] <= 'z') {
            str[i] = str[i] - 'a' + 'A';
        }
        i++;
    }
}

void fToLowerCase(char *str)
{
    int i = 0;
    if (str == NULL) return;
    while (str[i] != '\0') {
        if (str[i] >= 'A' && str[i] <= 'Z') {
            str[i] = str[i] - 'A' + 'a';
        }
        i++;
    }
}

/* ========================================================
 *  Nouvelles fonctions avec allocation dynamique (malloc)
 * ======================================================== */

/**
 * @brief Duplique une chaine avec malloc.
 */
char *fDuplicateString(char *sToDuplicate)
{
    int   iLen;
    char *pNouvelle;

    if (sToDuplicate == NULL) return NULL;

    iLen      = fGetLength(sToDuplicate);
    pNouvelle = (char *)malloc((iLen + 1) * sizeof(char));

    if (pNouvelle == NULL) return NULL;

    fCopyString(pNouvelle, sToDuplicate);
    return pNouvelle;
}

/**
 * @brief Insere sToInsert dans sToInsertInto a la position iIndex.
 */
char *fInsertString(const char *sToInsert, char *sToInsertInto, int iIndex)
{
    int   iLenInsert;
    int   iLenInto;
    int   iLenTotal;
    char *pResultat;
    int   i;
    int   j;

    if (sToInsert == NULL || sToInsertInto == NULL) return NULL;

    iLenInsert = fGetLength((char *)sToInsert);
    iLenInto   = fGetLength(sToInsertInto);

    /* Clamp l'index */
    if (iIndex < 0)        iIndex = 0;
    if (iIndex > iLenInto) iIndex = iLenInto;

    iLenTotal = iLenInsert + iLenInto;
    pResultat = (char *)malloc((iLenTotal + 1) * sizeof(char));

    if (pResultat == NULL) return NULL;

    /* Copier les caracteres avant l'index */
    for (i = 0; i < iIndex; i++) {
        pResultat[i] = sToInsertInto[i];
    }

    /* Inserer sToInsert */
    for (j = 0; j < iLenInsert; j++) {
        pResultat[iIndex + j] = sToInsert[j];
    }

    /* Copier le reste de sToInsertInto */
    for (i = iIndex; i <= iLenInto; i++) {
        pResultat[iLenInsert + i] = sToInsertInto[i];
    }

    return pResultat;
}

/**
 * @brief Extrait une sous-chaine entre start et end (inclus).
 */
char *fSubString(const char *str, int start, int end)
{
    int   iLen;
    int   iSubLen;
    char *pSub;
    int   i;

    if (str == NULL) return NULL;

    iLen = fGetLength((char *)str);

    /* Validation des bornes */
    if (start < 0)    start = 0;
    if (end >= iLen)  end   = iLen - 1;
    if (start > end)  return NULL;

    iSubLen = end - start + 1;
    pSub    = (char *)malloc((iSubLen + 1) * sizeof(char));

    if (pSub == NULL) return NULL;

    for (i = 0; i < iSubLen; i++) {
        pSub[i] = str[start + i];
    }
    pSub[iSubLen] = '\0';

    return pSub;
}

/**
 * @brief Concatene str1 et str2 dans une nouvelle chaine (malloc).
 */
char *fConcatenateString(char *str1, const char *str2)
{
    int   iLen1;
    int   iLen2;
    char *pResultat;
    int   i;
    int   j;

    if (str1 == NULL && str2 == NULL) return NULL;
    if (str1 == NULL) return fDuplicateString((char *)str2);
    if (str2 == NULL) return fDuplicateString(str1);

    iLen1     = fGetLength(str1);
    iLen2     = fGetLength((char *)str2);
    pResultat = (char *)malloc((iLen1 + iLen2 + 1) * sizeof(char));

    if (pResultat == NULL) return NULL;

    for (i = 0; i < iLen1; i++) {
        pResultat[i] = str1[i];
    }
    for (j = 0; j <= iLen2; j++) {  /* <= pour copier le '\0' */
        pResultat[iLen1 + j] = str2[j];
    }

    return pResultat;
}
