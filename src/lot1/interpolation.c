/*
 * interpolation.c : zoom et changement d'echelle (cours, chapitre 2).
 *
 * Agrandir une image, c'est inventer les pixels qui manquent.
 * La methode la plus simple : recopier le pixel d'origine le plus proche.
 */

#include "lot1.h"

/* Lit un canal en bornant les coordonnees au bord de l'image. */
static uint8_t lire_canal(const Image *src, int x, int y, int c)
{
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x >= src->largeur)
        x = src->largeur - 1;
    if (y >= src->hauteur)
        y = src->hauteur - 1;
    return src->data[(y * src->largeur + x) * src->canaux + c];
}

Image *zoom_plus_proche_voisin(const Image *src, int facteur)
{
    Image *dst;
    int x, y, c;

    if (!src || !src->data || facteur < 1)
        return NULL;
    if (src->canaux != 1 && src->canaux != 3)
        return NULL;

    dst = image_creer(src->largeur * facteur, src->hauteur * facteur, src->canaux);
    if (!dst)
        return NULL;

    for (y = 0; y < dst->hauteur; y++) {
        for (x = 0; x < dst->largeur; x++) {
            /* Le pixel destination (x,y) reprend le pixel source (x/facteur, y/facteur). */
            int sx = x / facteur;
            int sy = y / facteur;
            for (c = 0; c < src->canaux; c++)
                dst->data[(y * dst->largeur + x) * dst->canaux + c] = lire_canal(src, sx, sy, c);
        }
    }

    return dst;
}
