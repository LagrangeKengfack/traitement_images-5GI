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

Image *echantillonner(const Image *src, int facteur)
{
    Image *dst;
    int nl, nh, x, y, c;

    if (!src || !src->data || facteur < 1)
        return NULL;
    if (src->canaux != 1 && src->canaux != 3)
        return NULL;

    /* Division entiere : une image 5x5 avec facteur 2 devient 2x2. */
    nl = src->largeur / facteur;
    nh = src->hauteur / facteur;
    if (nl <= 0 || nh <= 0)
        return NULL;

    dst = image_creer(nl, nh, src->canaux);
    if (!dst)
        return NULL;

    for (y = 0; y < nh; y++) {
        for (x = 0; x < nl; x++) {
            for (c = 0; c < src->canaux; c++) {
                int src_i = ((y * facteur) * src->largeur + (x * facteur)) * src->canaux + c;
                int dst_i = (y * nl + x) * src->canaux + c;
                dst->data[dst_i] = src->data[src_i];
            }
        }
    }

    return dst;
}

Image *quantifier(const Image *src, int k_bits)
{
    Image *dst;
    int n, i, niveaux, max_niveau;

    if (!src || !src->data)
        return NULL;
    if (src->canaux != 1 && src->canaux != 3)
        return NULL;
    if (k_bits < 1 || k_bits > 8)
        return NULL;

    dst = image_creer(src->largeur, src->hauteur, src->canaux);
    if (!dst)
        return NULL;

    /* L = 2^k : 1 bit -> 2 niveaux, 8 bits -> 256 niveaux (image inchangee). */
    niveaux = 1 << k_bits;
    max_niveau = niveaux - 1;
    n = src->largeur * src->hauteur * src->canaux;

    for (i = 0; i < n; i++) {
        int pixel = src->data[i];
        /* On place le pixel sur le niveau le plus proche, puis on le ramene dans 0..255. */
        int niveau = (pixel * max_niveau + 127) / 255;
        dst->data[i] = (uint8_t)((niveau * 255 + max_niveau / 2) / max_niveau);
    }

    return dst;
}

long taille_stockage_bits(int m, int n, int k)
{
    if (m <= 0 || n <= 0 || k <= 0)
        return -1;
    /* Cast en long pour eviter un depassement sur de grandes images. */
    return (long)m * (long)n * (long)k;
}
