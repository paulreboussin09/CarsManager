/**
 * @file stringManager.h
 * @brief Module de gestion des chaines de caracteres avec allocation dynamique.
 *
 * Contient les fonctions de manipulation de chaines issues des TP ainsi que
 * les 4 nouvelles fonctions utilisant l'allocation dynamique de memoire.
 * OBLIGATOIRE : fDuplicateString, fInsertString, fSubString, fConcatenateString.
 */

#ifndef STRING_MANAGER_H
#define STRING_MANAGER_H

/* ===== Fonctions TP existantes ===== */

/**
 * @brief Retourne la longueur d'une chaine.
 * @param str Chaine a mesurer.
 * @return Nombre de caracteres (sans le '\0').
 */
int fGetLength(const char *str);

/**
 * @brief Copie src dans dest.
 * @param dest Buffer destination (doit etre assez grand).
 * @param src  Chaine source.
 */
void fCopyString(char *dest, const char *src);

/**
 * @brief Compare deux chaines.
 * @return 0 si egales, <0 si s1 < s2, >0 si s1 > s2.
 */
int fCompareString(const char *s1, const char *s2);

/**
 * @brief Convertit une chaine en majuscules (en place).
 * @param str Chaine a modifier.
 */
void fToUpperCase(char *str);

/**
 * @brief Convertit une chaine en minuscules (en place).
 * @param str Chaine a modifier.
 */
void fToLowerCase(char *str);

/* ===== Nouvelles fonctions avec allocation dynamique ===== */

/**
 * @brief Duplique une chaine avec allocation dynamique.
 * @param sToDuplicate Chaine a dupliquer.
 * @return Pointeur vers la nouvelle chaine (a liberer avec free()), NULL si erreur.
 */
char *fDuplicateString(char *sToDuplicate);

/**
 * @brief Insere une chaine dans une autre a un index donne.
 * @param sToInsert    Chaine a inserer.
 * @param sToInsertInto Chaine cible.
 * @param iIndex       Position d'insertion (0 = debut).
 * @return Nouvelle chaine resultante (a liberer avec free()), NULL si erreur.
 */
char *fInsertString(const char *sToInsert, char *sToInsertInto, int iIndex);

/**
 * @brief Extrait une sous-chaine entre deux indices (inclus).
 * @param str   Chaine source.
 * @param start Indice de debut (inclus).
 * @param end   Indice de fin (inclus).
 * @return Nouvelle sous-chaine (a liberer avec free()), NULL si erreur.
 */
char *fSubString(const char *str, int start, int end);

/**
 * @brief Concatene deux chaines dans une nouvelle chaine allouee dynamiquement.
 * @param str1 Premiere chaine.
 * @param str2 Deuxieme chaine.
 * @return Nouvelle chaine = str1 + str2 (a liberer avec free()), NULL si erreur.
 */
char *fConcatenateString(char *str1, const char *str2);

#endif /* STRING_MANAGER_H */
