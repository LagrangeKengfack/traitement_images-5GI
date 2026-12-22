/*
 * etiquetage.c : étiquetage des composantes connexes (two-pass algorithm).
 *
 * Lot 4 — connected component labeling, 4-connexité.
 *
 * Algorithme two-pass (Rosenfeld & Pfaltz) :
 *   Pass 1 : balayage raster, affectation de labels provisoires et
 *            enregistrement des équivalences dans une table Union-Find.
 *   Pass 2 : remplacement de chaque label provisoire par la racine de
 *            son ensemble (label canonique).
 *
 * src  : image binaire 1 canal (0 = fond, >0 = objet).
 * dst  : image 1 canal, même dimensions ; composante i → label i (1-based).
 *        Le fond reste à 0. Les labels sont compactés (1, 2, …, nb_labels).
 * *nb_labels : nombre de composantes trouvées.
 */

#include <stdlib.h>
#include "lot5.h"

/* ---- Union-Find (path compression + union by rank) ---- */
static int uf_find(int *parent, int x)
{
    while (parent[x] != x) {
        parent[x] = parent[parent[x]]; /* path compression (halving) */
        x = parent[x];
    }
    return x;
}

static void uf_union(int *parent, int *rang, int a, int b)
{
    a = uf_find(parent, a);
    b = uf_find(parent, b);
    if (a == b) return;
    if (rang[a] < rang[b]) { int t = a; a = b; b = t; }
    parent[b] = a;
    if (rang[a] == rang[b]) rang[a]++;
}

/* -------------------------------------------------------------------------
 * etiquetage
 * ------------------------------------------------------------------------- */
TdiStatus etiquetage(const Image *src, Image *dst, int *nb_labels)
{
    if (!src || !dst || !nb_labels)
        return TDI_ERR_ARG;
    if (src->canaux != 1 || dst->canaux != 1)
        return TDI_ERR_ARG;
    if (src->largeur != dst->largeur || src->hauteur != dst->hauteur)
        return TDI_ERR_DIM;

    int L = src->largeur;
    int H = src->hauteur;
    int n = L * H;

    /* Tableau de labels provisoires (0 = fond) */
    int *labels = calloc((size_t)n, sizeof *labels);
    /* Union-Find : taille maximale = n+1 (label 0 réservé au fond) */
    int *parent = malloc((size_t)(n + 1) * sizeof *parent);
    int *rang   = calloc((size_t)(n + 1), sizeof *rang);
    if (!labels || !parent || !rang) {
        free(labels); free(parent); free(rang);
        return TDI_ERR_MEM;
    }

    /* Initialisation Union-Find : chaque nœud est sa propre racine */
    for (int i = 0; i <= n; i++) parent[i] = i;

    int next_label = 0; /* prochain label disponible (1-based) */

    /* ---- Passe 1 ---- */
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < L; x++) {
            int idx = y * L + x;
            if (src->data[idx] == 0) {
                labels[idx] = 0; /* fond */
                continue;
            }

            int label_N = (y > 0) ? labels[(y - 1) * L + x] : 0;
            int label_O = (x > 0) ? labels[y * L + (x - 1)] : 0;

            if (label_N == 0 && label_O == 0) {
                /* Nouveau label */
                next_label++;
                labels[idx] = next_label;
            } else if (label_N != 0 && label_O == 0) {
                labels[idx] = label_N;
            } else if (label_N == 0 && label_O != 0) {
                labels[idx] = label_O;
            } else {
                /* Les deux voisins sont des objets : fusionner */
                int r_N = uf_find(parent, label_N);
                int r_O = uf_find(parent, label_O);
                uf_union(parent, rang, r_N, r_O);
                labels[idx] = (r_N < r_O) ? r_N : r_O;
                labels[idx] = uf_find(parent, label_N);
            }
        }
    }

    /* ---- Compactage des labels canoniques ---- */
    /* Associe chaque racine Union-Find à un label compact 1, 2, … */
    int *compact = calloc((size_t)(next_label + 1), sizeof *compact);
    if (!compact) {
        free(labels); free(parent); free(rang);
        return TDI_ERR_MEM;
    }

    int nb = 0;
    for (int i = 1; i <= next_label; i++) {
        int r = uf_find(parent, i);
        if (compact[r] == 0)
            compact[r] = ++nb;
    }

    /* ---- Passe 2 : écriture dans dst ---- */
    for (int i = 0; i < n; i++) {
        if (labels[i] == 0) {
            dst->data[i] = 0;
        } else {
            int r = uf_find(parent, labels[i]);
            /* Remapper le label compact sur [1..255], saturé à 255 */
            int lbl = compact[r];
            dst->data[i] = (uint8_t)(lbl <= 255 ? lbl : 255);
        }
    }

    *nb_labels = nb;

    free(labels);
    free(parent);
    free(rang);
    free(compact);
    return TDI_OK;
}
