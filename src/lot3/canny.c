/*
 * canny.c : suppression des non-maxima (cours C7, d.23-25).
 */
#include <math.h>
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
