/*
 * croissance_regions.c : segmentation par croissance de régions (region growing).
 *
 * Lot 3 — algorithme BFS à partir d'un pixel graine.
 *
 * Stratégie :
 *   - 4-voisinage (N, S, E, O).
 *   - Un pixel voisin est accepté si |val(voisin) - val(graine)| <= tolerance.
 *   - Les pixels acceptés sont marqués à 255 dans dst ; les autres restent à 0.
 */

#include <stdlib.h>
#include <stdint.h>
#include "lot5.h"

/* File FIFO circulaire pour le BFS */
typedef struct {
    int *xs;
    int *ys;
    int  tete;
    int  queue;
    int  capacite;
} Fifo;

static TdiStatus fifo_creer(Fifo *f, int capacite)
{
    f->xs       = malloc((size_t)capacite * sizeof *f->xs);
    f->ys       = malloc((size_t)capacite * sizeof *f->ys);
    f->tete     = 0;
    f->queue    = 0;
    f->capacite = capacite;
    if (!f->xs || !f->ys) {
        free(f->xs); free(f->ys);
        return TDI_ERR_MEM;
    }
    return TDI_OK;
}

static void fifo_liberer(Fifo *f)
{
    free(f->xs);
    free(f->ys);
}

static int fifo_vide(const Fifo *f)  { return f->tete == f->queue; }

static void fifo_enfiler(Fifo *f, int x, int y)
{
    f->xs[f->queue] = x;
    f->ys[f->queue] = y;
    f->queue = (f->queue + 1) % f->capacite;
}

static void fifo_defiler(Fifo *f, int *x, int *y)
{
    *x = f->xs[f->tete];
    *y = f->ys[f->tete];
    f->tete = (f->tete + 1) % f->capacite;
}

/* -------------------------------------------------------------------------
 * croissance_regions
 * ------------------------------------------------------------------------- */
TdiStatus croissance_regions(const Image *src, Image *dst,
                              int gx, int gy, uint8_t tolerance)
{
    if (!src || !dst)
        return TDI_ERR_ARG;
    if (src->canaux != 1 || dst->canaux != 1)
        return TDI_ERR_ARG;
    if (src->largeur != dst->largeur || src->hauteur != dst->hauteur)
        return TDI_ERR_DIM;
    if (gx < 0 || gx >= src->largeur || gy < 0 || gy >= src->hauteur)
        return TDI_ERR_ARG;

    int L = src->largeur;
    int H = src->hauteur;
    int n = L * H;

    /* Tableau des pixels visités (évite la re-visite) */
    uint8_t *visite = calloc((size_t)n, sizeof *visite);
    if (!visite)
        return TDI_ERR_MEM;

    /* Mise à zéro de dst */
    for (int i = 0; i < n; i++)
        dst->data[i] = 0;

    /* BFS — file de taille maximale = nombre total de pixels */
    Fifo f;
    if (fifo_creer(&f, n + 1) != TDI_OK) {
        free(visite);
        return TDI_ERR_MEM;
    }

    uint8_t val_graine = src->data[gy * L + gx];

    fifo_enfiler(&f, gx, gy);
    visite[gy * L + gx] = 1;
    dst->data[gy * L + gx] = 255;

    /* Décalages 4-voisinage : droite, gauche, bas, haut */
    static const int dx[4] = { 1, -1,  0,  0 };
    static const int dy[4] = { 0,  0,  1, -1 };

    while (!fifo_vide(&f)) {
        int cx, cy;
        fifo_defiler(&f, &cx, &cy);

        for (int d = 0; d < 4; d++) {
            int nx = cx + dx[d];
            int ny = cy + dy[d];

            if (nx < 0 || nx >= L || ny < 0 || ny >= H)
                continue;
            if (visite[ny * L + nx])
                continue;

            visite[ny * L + nx] = 1;

            uint8_t val = src->data[ny * L + nx];
            int     diff = (int)val - (int)val_graine;
            if (diff < 0) diff = -diff;

            if ((uint8_t)diff <= tolerance) {
                dst->data[ny * L + nx] = 255;
                fifo_enfiler(&f, nx, ny);
            }
        }
    }

    fifo_liberer(&f);
    free(visite);
    return TDI_OK;
}
