/*
 * kmeans.c : segmentation par K-means sur image en niveaux de gris.
 *
 * Lot 2 — K-means 1D (niveaux de gris, 1 canal).
 *
 * Algorithme :
 *   1. Initialisation des centroïdes par découpage uniforme de [0..255].
 *   2. Affectation de chaque pixel au centroïde le plus proche.
 *   3. Mise à jour des centroïdes (moyenne des pixels de chaque classe).
 *   4. Itérations jusqu'à convergence ou max_iter atteint.
 *   5. Chaque pixel de dst reçoit l'indice de sa classe remappé sur [0..255].
 */

#include <stdlib.h>
#include <math.h>
#include "lot5.h"

TdiStatus kmeans(const Image *src, Image *dst, int k, int max_iter)
{
    if (!src || !dst)
        return TDI_ERR_ARG;
    if (src->canaux != 1 || dst->canaux != 1)
        return TDI_ERR_ARG;
    if (src->largeur != dst->largeur || src->hauteur != dst->hauteur)
        return TDI_ERR_DIM;
    if (k < 1 || k > 256 || max_iter < 1)
        return TDI_ERR_ARG;

    int n = src->largeur * src->hauteur;

    /* Tableau des centroïdes (valeurs réelles) */
    double *centroides = malloc((size_t)k * sizeof *centroides);
    /* Tableau des labels (classe de chaque pixel) */
    int    *labels     = malloc((size_t)n * sizeof *labels);
    if (!centroides || !labels) {
        free(centroides);
        free(labels);
        return TDI_ERR_MEM;
    }

    /* Initialisation uniforme : centroïdes répartis sur [0..255] */
    for (int c = 0; c < k; c++)
        centroides[c] = (255.0 * c) / (k > 1 ? (k - 1) : 1);

    int converge = 0;
    for (int iter = 0; iter < max_iter && !converge; iter++) {

        /* ---- Étape E : affectation ---- */
        for (int i = 0; i < n; i++) {
            double val      = (double)src->data[i];
            double best_d   = fabs(val - centroides[0]);
            int    best_c   = 0;
            for (int c = 1; c < k; c++) {
                double d = fabs(val - centroides[c]);
                if (d < best_d) { best_d = d; best_c = c; }
            }
            labels[i] = best_c;
        }

        /* ---- Étape M : mise à jour des centroïdes ---- */
        double *somme = calloc((size_t)k, sizeof *somme);
        int    *count = calloc((size_t)k, sizeof *count);
        if (!somme || !count) {
            free(somme); free(count);
            free(centroides); free(labels);
            return TDI_ERR_MEM;
        }

        for (int i = 0; i < n; i++) {
            somme[labels[i]] += (double)src->data[i];
            count[labels[i]]++;
        }

        converge = 1;
        for (int c = 0; c < k; c++) {
            double nouveau = (count[c] > 0)
                             ? somme[c] / count[c]
                             : centroides[c];
            if (fabs(nouveau - centroides[c]) > 0.5)
                converge = 0;
            centroides[c] = nouveau;
        }

        free(somme);
        free(count);
    }

    /* ---- Écriture dans dst ---- */
    /* Chaque pixel reçoit le label remappé linéairement sur [0..255].
     * Si k == 1, tous les pixels reçoivent 0. */
    for (int i = 0; i < n; i++) {
        int label = labels[i];
        dst->data[i] = (k > 1)
                       ? (uint8_t)((label * 255) / (k - 1))
                       : 0u;
    }

    free(centroides);
    free(labels);
    return TDI_OK;
}
