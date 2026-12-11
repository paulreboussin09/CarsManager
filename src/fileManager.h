/**
 * @file fileManager.h
 * @brief Module de gestion des fichiers (texte et binaire).
 *
 * Fournit les utilitaires d'ouverture, lecture, ecriture et fermeture
 * de fichiers texte et binaires utilises par les autres modules.
 */

#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <stdio.h>

/* ===== Fichiers texte ===== */

/**
 * @brief Ouvre un fichier texte en mode lecture.
 * @param sPath Chemin du fichier.
 * @return Pointeur FILE*, NULL si echec.
 */
FILE *fOuvrirFichierLecture(const char *sPath);

/**
 * @brief Ouvre un fichier texte en mode ecriture (ecrase si existant).
 * @param sPath Chemin du fichier.
 * @return Pointeur FILE*, NULL si echec.
 */
FILE *fOuvrirFichierEcriture(const char *sPath);

/**
 * @brief Ouvre un fichier texte en mode ajout (append).
 * @param sPath Chemin du fichier.
 * @return Pointeur FILE*, NULL si echec.
 */
FILE *fOuvrirFichierAjout(const char *sPath);

/**
 * @brief Ferme un fichier ouvert.
 * @param pFichier Pointeur vers le fichier a fermer.
 */
void fFermerFichier(FILE *pFichier);

/**
 * @brief Ecrit une ligne dans un fichier texte (ajoute '\n').
 * @param pFichier Fichier destination.
 * @param sLigne   Contenu de la ligne.
 * @return 1 si succes, 0 si erreur.
 */
int fEcrireLigne(FILE *pFichier, const char *sLigne);

/**
 * @brief Lit une ligne depuis un fichier texte.
 * @param pFichier Fichier source.
 * @param sBuffer  Buffer de reception.
 * @param iSize    Taille maximale du buffer.
 * @return 1 si succes, 0 si fin de fichier ou erreur.
 */
int fLireLigne(FILE *pFichier, char *sBuffer, int iSize);

/* ===== Fichiers binaires ===== */

/**
 * @brief Ouvre un fichier binaire en lecture.
 * @param sPath Chemin du fichier.
 * @return Pointeur FILE*, NULL si echec.
 */
FILE *fOuvrirBinaireLecture(const char *sPath);

/**
 * @brief Ouvre un fichier binaire en ecriture.
 * @param sPath Chemin du fichier.
 * @return Pointeur FILE*, NULL si echec.
 */
FILE *fOuvrirBinaireEcriture(const char *sPath);

/**
 * @brief Verifie si un fichier existe.
 * @param sPath Chemin du fichier.
 * @return 1 si existe, 0 sinon.
 */
int fFichierExiste(const char *sPath);

#endif /* FILE_MANAGER_H */
