/*
 * profil.c : profils d'intensite (cours, chapitre 1).
 *
 * Un profil est une "coupe" 1D de l'image : on lit les pixels
 * d'une ligne, d'une colonne ou d'un segment, et on obtient
 * une suite de niveaux de gris.
 */

#include <stdlib.h>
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

/* Vrai si le point (x, y) est dans l'image. */
static int dans_image(const Image *src, int x, int y)
{
    return x >= 0 && y >= 0 && x < src->largeur && y < src->hauteur;
}

TdiStatus profil_segment(const Image *src, int x0, int y0, int x1, int y1,
                         uint8_t *profil, int *nb_points)
{
    int dx, dy, sx, sy, err, e2;
    int n = 0;

    if (!src || !src->data || !profil || !nb_points)
        return TDI_ERR_ARG;
    if (src->canaux != 1)
        return TDI_ERR_ARG;
    if (!dans_image(src, x0, y0) || !dans_image(src, x1, y1))
        return TDI_ERR_DIM;

    dx = abs(x1 - x0);
    dy = abs(y1 - y0);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    /* Bresenham : on avance pixel par pixel jusqu'au point d'arrivee. */
    for (;;) {
        profil[n++] = src->data[y0 * src->largeur + x0];
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }

    *nb_points = n;
    return TDI_OK;
}
