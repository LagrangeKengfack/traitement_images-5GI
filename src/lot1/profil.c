/*
 * profil.c : profils d'intensite (cours, chapitre 1).
 *
 * Un profil est une "coupe" 1D de l'image : on lit les pixels
 * d'une ligne, d'une colonne ou d'un segment, et on obtient
 * une suite de niveaux de gris.
 */

#include "lot1.h"

TdiStatus profil_ligne(const Image *src, int y, uint8_t *profil)
{
    int x;

    if (!src || !src->data || !profil)
        return TDI_ERR_ARG;
    if (src->canaux != 1)
        return TDI_ERR_ARG;
    if (y < 0 || y >= src->hauteur)
        return TDI_ERR_DIM;

    for (x = 0; x < src->largeur; x++)
        profil[x] = src->data[y * src->largeur + x];

    return TDI_OK;
}

TdiStatus profil_colonne(const Image *src, int x, uint8_t *profil)
{
    int y;

    if (!src || !src->data || !profil)
        return TDI_ERR_ARG;
    if (src->canaux != 1)
        return TDI_ERR_ARG;
    if (x < 0 || x >= src->largeur)
        return TDI_ERR_DIM;

    for (y = 0; y < src->hauteur; y++)
        profil[y] = src->data[y * src->largeur + x];

    return TDI_OK;
}
