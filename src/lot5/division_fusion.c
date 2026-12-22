/*
 * division_fusion.c : segmentation par division-fusion (quadtree split-merge).
 *
 * Lot 5 — approche quadtree.
 *
 * Étape 1 — Division récursive (split) :
 *   Un bloc est homogène si son écart-type <= seuil_ecart.
 *   Si un bloc n'est pas homogène ET que sa taille > min_taille, on le
 *   subdivise en 4 sous-blocs égaux (ou aussi égaux que possible).
 *
 * Étape 2 — Fusion (merge) :
 *   Après la division, on parcourt tous les blocs feuilles et on fusionne
 *   les blocs adjacents (4-voisinage au niveau des blocs) dont les moyennes
 *   diffèrent de moins de seuil_fusion.
 *   La fusion est itérée jusqu'à ce qu'aucune fusion supplémentaire ne soit
 *   possible (point fixe).
 *
 * Étape 3 — Rendu :
 *   Chaque pixel de dst reçoit la valeur moyenne (arrondie) de son bloc final.
 */

#include <stdlib.h>
#include <math.h>
#include "lot5.h"

/* =========================================================================
 * Structures internes
 * ========================================================================= */

/* Bloc quadtree : rectangle (x,y,w,h) + statistiques */
typedef struct Bloc {
    int x, y, w, h;   /* position et dimensions dans l'image */
    double moyenne;
    double ecart_type;
    int    feuille;    /* 1 si feuille (non subdivisé), 0 sinon */
    int    groupe;     /* identifiant du groupe après fusion (-1 = non assigné) */
    struct Bloc *enfants[4]; /* NW, NE, SW, SE */
} Bloc;

/* Tableau dynamique de pointeurs vers les blocs feuilles */
typedef struct {
    Bloc **data;
    int    taille;
    int    capacite;
} ListeBlocs;

static TdiStatus liste_ajouter(ListeBlocs *l, Bloc *b)
{
    if (l->taille == l->capacite) {
        int nc = l->capacite * 2;
        Bloc **tmp = realloc(l->data, (size_t)nc * sizeof *tmp);
        if (!tmp) return TDI_ERR_MEM;
        l->data     = tmp;
        l->capacite = nc;
    }
    l->data[l->taille++] = b;
    return TDI_OK;
}

/* =========================================================================
 * Calcul des statistiques d'un bloc
 * ========================================================================= */
static void bloc_stats(const Image *src, Bloc *b)
{
    int L = src->largeur;
    double somme = 0.0, somme2 = 0.0;
    int n = b->w * b->h;

    for (int row = b->y; row < b->y + b->h; row++) {
        for (int col = b->x; col < b->x + b->w; col++) {
            double v = (double)src->data[row * L + col];
            somme  += v;
            somme2 += v * v;
        }
    }

    b->moyenne    = somme / n;
    double var    = somme2 / n - b->moyenne * b->moyenne;
    b->ecart_type = (var > 0.0) ? sqrt(var) : 0.0;
}

/* =========================================================================
 * Allocation / libération d'un bloc
 * ========================================================================= */
static Bloc *bloc_creer(int x, int y, int w, int h)
{
    Bloc *b = malloc(sizeof *b);
    if (!b) return NULL;
    b->x = x; b->y = y; b->w = w; b->h = h;
    b->moyenne = 0.0; b->ecart_type = 0.0;
    b->feuille = 1;
    b->groupe  = -1;
    b->enfants[0] = b->enfants[1] = b->enfants[2] = b->enfants[3] = NULL;
    return b;
}

static void bloc_liberer(Bloc *b)
{
    if (!b) return;
    for (int i = 0; i < 4; i++) bloc_liberer(b->enfants[i]);
    free(b);
}

/* =========================================================================
 * Phase 1 : division récursive
 * ========================================================================= */
static TdiStatus diviser(const Image *src, Bloc *b,
                          double seuil_ecart, int min_taille,
                          ListeBlocs *feuilles)
{
    bloc_stats(src, b);

    /* Bloc homogène ou trop petit → feuille */
    if (b->ecart_type <= seuil_ecart || b->w <= min_taille || b->h <= min_taille) {
        b->feuille = 1;
        return liste_ajouter(feuilles, b);
    }

    /* Subdivision en 4 */
    b->feuille = 0;
    int hw = b->w / 2, hh = b->h / 2;
    int rw = b->w - hw, rh = b->h - hh; /* reste pour blocs droits/bas */

    b->enfants[0] = bloc_creer(b->x,      b->y,      hw, hh); /* NW */
    b->enfants[1] = bloc_creer(b->x + hw, b->y,      rw, hh); /* NE */
    b->enfants[2] = bloc_creer(b->x,      b->y + hh, hw, rh); /* SW */
    b->enfants[3] = bloc_creer(b->x + hw, b->y + hh, rw, rh); /* SE */

    for (int i = 0; i < 4; i++) {
        if (!b->enfants[i]) return TDI_ERR_MEM;
        TdiStatus s = diviser(src, b->enfants[i], seuil_ecart, min_taille, feuilles);
        if (s != TDI_OK) return s;
    }
    return TDI_OK;
}

/* =========================================================================
 * Phase 2 : fusion
 * Deux blocs feuilles sont fusionnés si leurs rectangles sont adjacents
 * (partagent un bord commun) ET |moyenne_a - moyenne_b| < seuil_fusion.
 * On utilise un algorithme Union-Find simplifié sur les indices de feuilles.
 * ========================================================================= */

/* Vérifie si deux blocs partagent un bord commun (4-adjacence de blocs). */
static int blocs_adjacents(const Bloc *a, const Bloc *b)
{
    /* Adjacents horizontalement : même plage verticale ET bords horizontaux contigus */
    int v_overlap = (a->y < b->y + b->h) && (b->y < a->y + a->h);
    int h_contig  = (a->x + a->w == b->x) || (b->x + b->w == a->x);
    if (v_overlap && h_contig) return 1;

    /* Adjacents verticalement */
    int h_overlap = (a->x < b->x + b->w) && (b->x < a->x + a->w);
    int v_contig  = (a->y + a->h == b->y) || (b->y + b->h == a->y);
    if (h_overlap && v_contig) return 1;

    return 0;
}

static int uf_find2(int *parent, int x)
{
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}
static void uf_union2(int *parent, int a, int b)
{
    a = uf_find2(parent, a);
    b = uf_find2(parent, b);
    if (a != b) parent[b] = a;
}

static TdiStatus fusionner(ListeBlocs *feuilles, double seuil_fusion)
{
    int n = feuilles->taille;
    if (n == 0) return TDI_OK;

    int *parent = malloc((size_t)n * sizeof *parent);
    if (!parent) return TDI_ERR_MEM;
    for (int i = 0; i < n; i++) parent[i] = i;

    /* Itérer jusqu'au point fixe */
    int modifie = 1;
    while (modifie) {
        modifie = 0;
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                Bloc *a = feuilles->data[i];
                Bloc *b = feuilles->data[j];
                int ra  = uf_find2(parent, i);
                int rb  = uf_find2(parent, j);
                if (ra == rb) continue; /* déjà fusionnés */
                if (!blocs_adjacents(a, b)) continue;
                double diff = feuilles->data[ra]->moyenne - feuilles->data[rb]->moyenne;
                if (diff < 0.0) diff = -diff;
                if (diff < seuil_fusion) {
                    uf_union2(parent, i, j);
                    modifie = 1;
                }
            }
        }
    }

    /* Assigner les groupes */
    for (int i = 0; i < n; i++)
        feuilles->data[i]->groupe = uf_find2(parent, i);

    /* Recalculer la moyenne de chaque groupe */
    double *somme_g = calloc((size_t)n, sizeof *somme_g);
    int    *count_g = calloc((size_t)n, sizeof *count_g);
    if (!somme_g || !count_g) {
        free(parent); free(somme_g); free(count_g);
        return TDI_ERR_MEM;
    }

    for (int i = 0; i < n; i++) {
        int g = feuilles->data[i]->groupe;
        somme_g[g] += feuilles->data[i]->moyenne * feuilles->data[i]->w * feuilles->data[i]->h;
        count_g[g] += feuilles->data[i]->w * feuilles->data[i]->h;
    }

    /* Mettre à jour la moyenne de chaque feuille avec la moyenne du groupe */
    for (int i = 0; i < n; i++) {
        int g = feuilles->data[i]->groupe;
        if (count_g[g] > 0)
            feuilles->data[i]->moyenne = somme_g[g] / count_g[g];
    }

    free(parent);
    free(somme_g);
    free(count_g);
    return TDI_OK;
}

/* =========================================================================
 * Phase 3 : rendu dans dst
 * ========================================================================= */
static void rendre(Image *dst, const ListeBlocs *feuilles)
{
    int L = dst->largeur;
    for (int i = 0; i < feuilles->taille; i++) {
        const Bloc *b   = feuilles->data[i];
        uint8_t     val = (uint8_t)(b->moyenne < 0.0   ? 0   :
                                    b->moyenne > 255.0 ? 255 :
                                    (b->moyenne + 0.5));
        for (int row = b->y; row < b->y + b->h; row++)
            for (int col = b->x; col < b->x + b->w; col++)
                dst->data[row * L + col] = val;
    }
}

/* =========================================================================
 * Point d'entrée public
 * ========================================================================= */
TdiStatus division_fusion(const Image *src, Image *dst,
                           double seuil_ecart, double seuil_fusion,
                           int min_taille)
{
    if (!src || !dst)
        return TDI_ERR_ARG;
    if (src->canaux != 1 || dst->canaux != 1)
        return TDI_ERR_ARG;
    if (src->largeur != dst->largeur || src->hauteur != dst->hauteur)
        return TDI_ERR_DIM;
    if (seuil_ecart < 0.0 || seuil_fusion < 0.0 || min_taille < 1)
        return TDI_ERR_ARG;

    /* Créer le bloc racine */
    Bloc *racine = bloc_creer(0, 0, src->largeur, src->hauteur);
    if (!racine) return TDI_ERR_MEM;

    /* Initialiser la liste des feuilles */
    ListeBlocs feuilles;
    feuilles.capacite = 64;
    feuilles.taille   = 0;
    feuilles.data     = malloc((size_t)feuilles.capacite * sizeof *feuilles.data);
    if (!feuilles.data) { bloc_liberer(racine); return TDI_ERR_MEM; }

    /* Phase 1 : division */
    TdiStatus s = diviser(src, racine, seuil_ecart, min_taille, &feuilles);
    if (s != TDI_OK) goto fin;

    /* Phase 2 : fusion */
    s = fusionner(&feuilles, seuil_fusion);
    if (s != TDI_OK) goto fin;

    /* Phase 3 : rendu */
    rendre(dst, &feuilles);

fin:
    free(feuilles.data);
    bloc_liberer(racine);
    return s;
}
