/*
 * canny.c : suppression des non-maxima, seuillage par hystérésis et détecteur de Canny
 * (cours C5 d.35, 41 ; C7 d.23-27).
 */
#include <math.h>
#include <stdlib.h>
#include "lot3_interne.h"

#define PI 3.14159265358979323846           /* M_PI n'existe pas en C11 strict */

/* Norme au pixel (x, y), 0 hors image. */
static double norme_en(const ImageF *n, int x, int y)
{
    if (x < 0 || y < 0 || x >= n->largeur || y >= n->hauteur)
        return 0.0;
    return n->data[(size_t)y * n->largeur + x];
}

ImageF *suppression_non_maxima(const ImageF *norme, const ImageF *direction)
{
    if (!lot3_imagef_valide(norme) || !lot3_imagef_valide(direction)
        || norme->largeur != direction->largeur || norme->hauteur != direction->hauteur)
        return NULL;
    int w = norme->largeur, h = norme->hauteur;
    ImageF *dst = imagef_creer(w, h);
    if (!dst)
        return NULL;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t p = (size_t)y * w + x;
            double g = norme->data[p];
            if (g <= 0.0)
                continue;

            /* Angle ramené dans [0, 180[ degrés : une direction et son opposée ont les mêmes voisins. */
            double a = direction->data[p] * 180.0 / PI;
            a = fmod(a, 180.0);
            if (a < 0.0)
                a += 180.0;
            int dx, dy;                         /* pas vers le voisin « avant » (y vers le bas) */
            if (a < 22.5 || a >= 157.5) { dx = 1; dy = 0; }      /* gradient horizontal */
            else if (a < 67.5)          { dx = 1; dy = 1; }      /* 45° : vers le bas à droite */
            else if (a < 112.5)         { dx = 0; dy = 1; }      /* gradient vertical */
            else                        { dx = -1; dy = 1; }     /* 135° : vers le bas à gauche */

            if (g > norme_en(norme, x - dx, y - dy) && g >= norme_en(norme, x + dx, y + dy))
                dst->data[p] = g;
        }
    }
    return dst;
}

Image *seuillage_hysteresis(const ImageF *norme, double seuil_bas, double seuil_haut)
{
    if (!lot3_imagef_valide(norme) || !(seuil_bas <= seuil_haut))
        return NULL;
    int w = norme->largeur, h = norme->hauteur;
    size_t n = (size_t)w * h;
    Image *dst = image_creer(w, h, 1);
    size_t *pile = malloc(n * sizeof *pile);   /* chaque pixel y entre au plus une fois */
    if (!dst || !pile) {
        image_liberer(dst);
        free(pile);
        return NULL;
    }

    /* (1) Seuil haut : pixels de contour sûrs. */
    size_t sommet = 0;
    for (size_t p = 0; p < n; p++)
        if (norme->data[p] > seuil_haut) {
            dst->data[p] = 255;
            pile[sommet++] = p;
        }

    /* (2) Ajout des pixels connectés (8-connexité) supérieurs au seuil bas, de proche en proche. */
    while (sommet > 0) {
        size_t p = pile[--sommet];
        int x = (int)(p % (size_t)w), y = (int)(p / (size_t)w);
        for (int d = 0; d < 8; d++) {
            int nx = x + lot3_dx8(d), ny = y + lot3_dy8(d);
            if (nx < 0 || ny < 0 || nx >= w || ny >= h)
                continue;
            size_t q = (size_t)ny * w + nx;
            if (!dst->data[q] && norme->data[q] > seuil_bas) {
                dst->data[q] = 255;
                pile[sommet++] = q;
            }
        }
    }
    free(pile);
    return dst;
}

Image *canny(const Image *src, double sigma, double seuil_bas, double seuil_haut)
{
    if (!lot3_gris_valide(src) || !(sigma > 0.0) || sigma > 1e6 || !(seuil_bas <= seuil_haut))
        return NULL;

    /* (1) Lissage gaussien : noyau assez grand pour contenir +/- 3 sigma. Bords en miroir à chaque étape. */
    int taille = 2 * (int)ceil(3.0 * sigma) + 1;
    Image *lisse = filtre_gaussien(src, taille, sigma, BORD_MIROIR);

    /* (2) Gradient de Sobel : norme et direction. */
    ImageF *gx = NULL, *gy = NULL;
    TdiStatus st = lisse ? sobel(lisse, BORD_MIROIR, &gx, &gy) : TDI_ERR_MEM;
    ImageF *norme = st == TDI_OK ? norme_gradient(gx, gy, 0) : NULL;
    ImageF *dir = st == TDI_OK ? direction_gradient(gx, gy) : NULL;

    /* (3) Suppression des non-maxima, puis (4) hystérésis. */
    ImageF *fins = norme && dir ? suppression_non_maxima(norme, dir) : NULL;
    Image *contours = fins ? seuillage_hysteresis(fins, seuil_bas, seuil_haut) : NULL;

    imagef_liberer(fins);
    imagef_liberer(dir);
    imagef_liberer(norme);
    imagef_liberer(gx);
    imagef_liberer(gy);
    image_liberer(lisse);
    return contours;
}
