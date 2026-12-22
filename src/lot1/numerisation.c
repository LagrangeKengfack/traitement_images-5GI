/*
 * numerisation.c : conversion couleur -> gris (cours, chapitre 1).
 *
 * Une image couleur a 3 valeurs par pixel (R, G, B).
 * Une image en niveaux de gris n'en a qu'une : la luminance.
 */

#include "lot1.h"

/* Arrondit un reel vers l'entier le plus proche, puis le borne dans 0..255. */
static uint8_t borner_octet(double v)
{
    if (v < 0.0)
        return 0;
    if (v > 255.0)
        return 255;
    return (uint8_t)(v + 0.5);
}

Image *rgb_vers_gris(const Image *src)
{
    Image *dst;
    int n, i;

    if (!src || !src->data || src->canaux != 3)
        return NULL;
    if (src->largeur <= 0 || src->hauteur <= 0)
        return NULL;

    dst = image_creer(src->largeur, src->hauteur, 1);
    if (!dst)
        return NULL;

    n = src->largeur * src->hauteur;
    for (i = 0; i < n; i++) {
        uint8_t r = src->data[3 * i];
        uint8_t g = src->data[3 * i + 1];
        uint8_t b = src->data[3 * i + 2];
        /* Poids classiques : l'oeil est plus sensible au vert qu'au bleu. */
        double y = 0.299 * r + 0.587 * g + 0.114 * b;
        dst->data[i] = borner_octet(y);
    }

    return dst;
}

Image *extraire_canal(const Image *src, char canal)
{
    Image *dst;
    int n, i, indice;

    if (!src || !src->data || src->canaux != 3)
        return NULL;

    /* On ramene la lettre en majuscule pour accepter 'r', 'g' ou 'b'. */
    if (canal >= 'a' && canal <= 'z')
        canal = (char)(canal - 'a' + 'A');

    if (canal == 'R')
        indice = 0;
    else if (canal == 'G')
        indice = 1;
    else if (canal == 'B')
        indice = 2;
    else
        return NULL;

    dst = image_creer(src->largeur, src->hauteur, 1);
    if (!dst)
        return NULL;

    n = src->largeur * src->hauteur;
    for (i = 0; i < n; i++)
        dst->data[i] = src->data[3 * i + indice];

    return dst;
}
