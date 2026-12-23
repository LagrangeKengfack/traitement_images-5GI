/*
 * statistiques.c : implémentation des mesures statistiques du lot 2
 * (chapitre 2 du cours de traitement d'images : luminance, contrastes, dynamique).
 */
#include <math.h>
#include "lot2.h"

/* Vérifie la validité structurelle d'une image (dimensions et canaux). */
static int image_valide(const Image *img)
{
    return img != NULL &&
           img->data != NULL &&
           img->largeur > 0 &&
           img->hauteur > 0 &&
           (img->canaux == 1 || img->canaux == 3);
}

double luminance(const Image *img)
{
    if (!image_valide(img))
        return -1.0;

    size_t total = (size_t)img->largeur * (size_t)img->hauteur * (size_t)img->canaux;
    uint64_t somme = 0;
    for (size_t i = 0; i < total; i++)
        somme += img->data[i];

    return (double)somme / (double)total;
}

double contraste_ecart_type(const Image *img)
{
    if (!image_valide(img))
        return -1.0;

    double moy = luminance(img);
    size_t total = (size_t)img->largeur * (size_t)img->hauteur * (size_t)img->canaux;
    double somme_carres = 0.0;

    for (size_t i = 0; i < total; i++) {
        double ecart = (double)img->data[i] - moy;
        somme_carres += ecart * ecart;
    }

    double variance = somme_carres / (double)total;
    if (variance < 0.0)
        variance = 0.0;

    return sqrt(variance);
}

TdiStatus dynamique(const Image *img, uint8_t *valeur_min, uint8_t *valeur_max)
{
    if (!img || !img->data || !valeur_min || !valeur_max)
        return TDI_ERR_ARG;
    if (img->largeur <= 0 || img->hauteur <= 0 || (img->canaux != 1 && img->canaux != 3))
        return TDI_ERR_DIM;

    size_t total = (size_t)img->largeur * (size_t)img->hauteur * (size_t)img->canaux;
    uint8_t vmin = img->data[0];
    uint8_t vmax = img->data[0];

    for (size_t i = 1; i < total; i++) {
        uint8_t v = img->data[i];
        if (v < vmin)
            vmin = v;
        if (v > vmax)
            vmax = v;
    }

    *valeur_min = vmin;
    *valeur_max = vmax;
    return TDI_OK;
}

double contraste_min_max(const Image *img)
{
    uint8_t vmin = 0;
    uint8_t vmax = 0;

    if (dynamique(img, &vmin, &vmax) != TDI_OK)
        return -1.0;

    int somme = (int)vmax + (int)vmin;
    if (somme == 0)
        return 0.0;

    return (double)((int)vmax - (int)vmin) / (double)somme;
}
