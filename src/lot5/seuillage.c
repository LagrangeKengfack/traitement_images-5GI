/*
 * seuillage.c : seuillage global et seuillage automatique d'Otsu.
 *
 * Lot 1 — segmentation par seuillage.
 */

#include <stdlib.h>
#include "lot5.h"

/* -------------------------------------------------------------------------
 * seuillage_global
 * Applique un seuil fixe à une image en niveaux de gris.
 * Pixels >= seuil → 255, sinon → 0.
 * ------------------------------------------------------------------------- */
TdiStatus seuillage_global(const Image *src, Image *dst, uint8_t seuil)
{
    if (!src || !dst)
        return TDI_ERR_ARG;
    if (src->canaux != 1 || dst->canaux != 1)
        return TDI_ERR_ARG;
    if (src->largeur != dst->largeur || src->hauteur != dst->hauteur)
        return TDI_ERR_DIM;

    int n = src->largeur * src->hauteur;
    for (int i = 0; i < n; i++)
        dst->data[i] = (src->data[i] >= seuil) ? 255u : 0u;

    return TDI_OK;
}

/* -------------------------------------------------------------------------
 * seuillage_otsu
 * Calcule le seuil optimal par la méthode d'Otsu (maximisation de la variance
 * inter-classe), puis applique ce seuil.
 * ------------------------------------------------------------------------- */
TdiStatus seuillage_otsu(const Image *src, Image *dst)
{
    if (!src || !dst)
        return TDI_ERR_ARG;
    if (src->canaux != 1 || dst->canaux != 1)
        return TDI_ERR_ARG;
    if (src->largeur != dst->largeur || src->hauteur != dst->hauteur)
        return TDI_ERR_DIM;

    int n = src->largeur * src->hauteur;

    /* 1. Calcul de l'histogramme normalisé. */
    double hist[256] = {0.0};
    for (int i = 0; i < n; i++)
        hist[src->data[i]] += 1.0;
    for (int t = 0; t < 256; t++)
        hist[t] /= (double)n;

    /* 2. Recherche du seuil maximisant la variance inter-classe. */
    double best_var = -1.0;
    uint8_t best_t  = 0;

    double w0 = 0.0, mu0 = 0.0;
    /* Moyenne globale */
    double mu_total = 0.0;
    for (int t = 0; t < 256; t++)
        mu_total += t * hist[t];

    for (int t = 0; t < 255; t++) {
        w0  += hist[t];
        mu0 += t * hist[t];

        double w1 = 1.0 - w0;
        if (w0 <= 0.0 || w1 <= 0.0)
            continue;

        double m0  = mu0 / w0;
        double m1  = (mu_total - mu0) / w1;
        double var = w0 * w1 * (m0 - m1) * (m0 - m1);

        if (var > best_var) {
            best_var = var;
            best_t   = (uint8_t)t;
        }
    }

    return seuillage_global(src, dst, best_t);
}
