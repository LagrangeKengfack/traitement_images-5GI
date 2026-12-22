/*
 * laplacien.c : laplacien et passages par zéro (cours C5, d.21-26).
 */
#include <math.h>
#include "lot3_interne.h"

static const double LAPLACIEN_4[9] = { 0, 1, 0,   1, -4, 1,   0, 1, 0 };
static const double LAPLACIEN_8[9] = { 1, 1, 1,   1, -8, 1,   1, 1, 1 };

ImageF *laplacien(const Image *src, int voisinage, TdiBord bord)
{
    if (voisinage != 4 && voisinage != 8)
        return NULL;
    ImageF *k = imagef_creer(3, 3);
    if (!k)
        return NULL;
    const double *m = voisinage == 4 ? LAPLACIEN_4 : LAPLACIEN_8;
    for (int i = 0; i < 9; i++)
        k->data[i] = m[i];                      /* masque symétrique : convolution = masque tel quel */
    ImageF *lap = convolution2d(src, k, bord);  /* somme nulle : pas de division */
    imagef_liberer(k);
    return lap;
}

/* a et b de signes strictement opposés, avec un saut |a - b| > seuil. */
static int change_de_signe(double a, double b, double seuil)
{
    return ((a > 0.0 && b < 0.0) || (a < 0.0 && b > 0.0)) && fabs(a - b) > seuil;
}

Image *passages_par_zero(const ImageF *lap, double seuil)
{
    if (!lot3_imagef_valide(lap))
        return NULL;
    int w = lap->largeur, h = lap->hauteur;
    Image *dst = image_creer(w, h, 1);
    if (!dst)
        return NULL;
    const double *L = lap->data;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t p = (size_t)y * w + x;
            /* Voisin de droite puis voisin du bas : chaque paire n'est examinée qu'une fois. */
            size_t q[2];
            int nq = 0;
            if (x + 1 < w) q[nq++] = p + 1;
            if (y + 1 < h) q[nq++] = p + (size_t)w;
            for (int k = 0; k < nq; k++)
                if (change_de_signe(L[p], L[q[k]], seuil))
                    dst->data[fabs(L[q[k]]) < fabs(L[p]) ? q[k] : p] = 255;

            /* Pixel exactement nul entre deux voisins opposés de signes contraires. */
            if (L[p] == 0.0
                && ((x > 0 && x + 1 < w && change_de_signe(L[p - 1], L[p + 1], seuil))
                    || (y > 0 && y + 1 < h && change_de_signe(L[p - (size_t)w], L[p + (size_t)w], seuil))))
                dst->data[p] = 255;
        }
    }
    return dst;
}
