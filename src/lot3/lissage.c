/*
 * lissage.c : noyaux et filtres moyenneur et gaussien (cours C3, d.16-20).
 */
#include <math.h>
#include "lot3_interne.h"

ImageF *noyau_moyenneur(int n)
{
    if (n <= 0 || n % 2 == 0)
        return NULL;
    ImageF *k = imagef_creer(n, n);
    if (!k)
        return NULL;
    for (size_t i = 0; i < (size_t)n * n; i++)
        k->data[i] = 1.0 / ((double)n * n);
    return k;
}

/* Convolution par un noyau puis retour en image 8 bits ; libère le noyau. */
static Image *lisser(const Image *src, ImageF *noyau, TdiBord bord)
{
    ImageF *f = convolution2d(src, noyau, bord);
    Image *dst = lot3_vers_image(f);
    imagef_liberer(f);
    imagef_liberer(noyau);
    return dst;
}

Image *filtre_moyenneur(const Image *src, int n, TdiBord bord)
{
    if (!lot3_gris_valide(src))
        return NULL;
    ImageF *k = noyau_moyenneur(n);
    return k ? lisser(src, k, bord) : NULL;
}

ImageF *noyau_gaussien(int taille, double sigma)
{
    if (taille <= 0 || taille % 2 == 0 || !(sigma > 0.0))
        return NULL;
    ImageF *k = imagef_creer(taille, taille);
    if (!k)
        return NULL;

    int r = taille / 2;
    double s = 0.0;
    for (int j = 0; j < taille; j++) {
        for (int i = 0; i < taille; i++) {
            double x = i - r, y = j - r;
            double g = exp(-(x * x + y * y) / (2.0 * sigma * sigma));
            k->data[(size_t)j * taille + i] = g;
            s += g;
        }
    }
    for (size_t i = 0; i < (size_t)taille * taille; i++)
        k->data[i] /= s;                        /* somme des coefficients = 1 */
    return k;
}

Image *filtre_gaussien(const Image *src, int taille, double sigma, TdiBord bord)
{
    if (!lot3_gris_valide(src))
        return NULL;
    ImageF *k = noyau_gaussien(taille, sigma);
    return k ? lisser(src, k, bord) : NULL;
}
