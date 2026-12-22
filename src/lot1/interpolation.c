/*
 * interpolation.c : zoom et changement d'echelle (cours, chapitre 2).
 *
 * Agrandir une image, c'est inventer les pixels qui manquent.
 * La methode la plus simple : recopier le pixel d'origine le plus proche.
 */

#include <math.h>
#include "lot1.h"

/* Lit un canal en bornant les coordonnees au bord de l'image. */
static uint8_t lire_canal(const Image *src, int x, int y, int c)
{
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x >= src->largeur)
        x = src->largeur - 1;
    if (y >= src->hauteur)
        y = src->hauteur - 1;
    return src->data[(y * src->largeur + x) * src->canaux + c];
}

Image *zoom_plus_proche_voisin(const Image *src, int facteur)
{
    Image *dst;
    int x, y, c;

    if (!src || !src->data || facteur < 1)
        return NULL;
    if (src->canaux != 1 && src->canaux != 3)
        return NULL;

    dst = image_creer(src->largeur * facteur, src->hauteur * facteur, src->canaux);
    if (!dst)
        return NULL;

    for (y = 0; y < dst->hauteur; y++) {
        for (x = 0; x < dst->largeur; x++) {
            /* Le pixel destination (x,y) reprend le pixel source (x/facteur, y/facteur). */
            int sx = x / facteur;
            int sy = y / facteur;
            for (c = 0; c < src->canaux; c++)
                dst->data[(y * dst->largeur + x) * dst->canaux + c] = lire_canal(src, sx, sy, c);
        }
    }

    return dst;
}

/* Arrondit et borne une valeur dans 0..255. */
static uint8_t borner_octet(double v)
{
    if (v < 0.0)
        return 0;
    if (v > 255.0)
        return 255;
    return (uint8_t)(v + 0.5);
}

/*
 * Interpolation bilineaire au point reel (sx, sy).
 * On prend les 4 pixels autour, puis on moyenne selon la distance.
 */
static uint8_t bilineaire_canal(const Image *src, double sx, double sy, int c)
{
    int x0 = (int)sx;
    int y0 = (int)sy;
    double dx = sx - x0;
    double dy = sy - y0;
    double v00 = lire_canal(src, x0, y0, c);
    double v10 = lire_canal(src, x0 + 1, y0, c);
    double v01 = lire_canal(src, x0, y0 + 1, c);
    double v11 = lire_canal(src, x0 + 1, y0 + 1, c);
    double haut = v00 * (1.0 - dx) + v10 * dx;
    double bas  = v01 * (1.0 - dx) + v11 * dx;
    return borner_octet(haut * (1.0 - dy) + bas * dy);
}

Image *zoom_bilineaire(const Image *src, int facteur)
{
    Image *dst;
    int x, y, c;

    if (!src || !src->data || facteur < 1)
        return NULL;
    if (src->canaux != 1 && src->canaux != 3)
        return NULL;

    dst = image_creer(src->largeur * facteur, src->hauteur * facteur, src->canaux);
    if (!dst)
        return NULL;

    for (y = 0; y < dst->hauteur; y++) {
        for (x = 0; x < dst->largeur; x++) {
            double sx = (double)x / (double)facteur;
            double sy = (double)y / (double)facteur;
            for (c = 0; c < src->canaux; c++)
                dst->data[(y * dst->largeur + x) * dst->canaux + c] =
                    bilineaire_canal(src, sx, sy, c);
        }
    }

    return dst;
}

/*
 * Noyau cubique de Keys (a = -0.5).
 * Pour t = 0.5, on retrouve exactement la formule du cours /16.
 */
static double poids_cubique(double t)
{
    double a = -0.5;
    double at = fabs(t);

    if (at <= 1.0)
        return (a + 2.0) * at * at * at - (a + 3.0) * at * at + 1.0;
    if (at < 2.0)
        return a * at * at * at - 5.0 * a * at * at + 8.0 * a * at - 4.0 * a;
    return 0.0;
}

/* Interpolation bicubique : moyenne ponderee des 16 voisins. */
static uint8_t bicubique_canal(const Image *src, double sx, double sy, int c)
{
    int x0 = (int)floor(sx);
    int y0 = (int)floor(sy);
    double somme = 0.0;
    int i, j;

    for (j = -1; j <= 2; j++) {
        for (i = -1; i <= 2; i++) {
            double wx = poids_cubique(sx - (x0 + i));
            double wy = poids_cubique(sy - (y0 + j));
            somme += wx * wy * lire_canal(src, x0 + i, y0 + j, c);
        }
    }
    return borner_octet(somme);
}

Image *zoom_bicubique(const Image *src, int facteur)
{
    Image *dst;
    int x, y, c;

    if (!src || !src->data || facteur < 1)
        return NULL;
    if (src->canaux != 1 && src->canaux != 3)
        return NULL;

    dst = image_creer(src->largeur * facteur, src->hauteur * facteur, src->canaux);
    if (!dst)
        return NULL;

    for (y = 0; y < dst->hauteur; y++) {
        for (x = 0; x < dst->largeur; x++) {
            double sx = (double)x / (double)facteur;
            double sy = (double)y / (double)facteur;
            for (c = 0; c < src->canaux; c++)
                dst->data[(y * dst->largeur + x) * dst->canaux + c] =
                    bicubique_canal(src, sx, sy, c);
        }
    }

    return dst;
}

/* Convertit une coordonnee de l'image destination vers l'image source. */
static double vers_source(int coord_dst, int taille_dst, int taille_src)
{
    if (taille_dst <= 1 || taille_src <= 1)
        return 0.0;
    return (double)coord_dst * (double)(taille_src - 1) / (double)(taille_dst - 1);
}

Image *redimensionner(const Image *src, int nouvelle_largeur, int nouvelle_hauteur,
                      Lot1Interp methode)
{
    Image *dst;
    int x, y, c;

    if (!src || !src->data)
        return NULL;
    if (src->canaux != 1 && src->canaux != 3)
        return NULL;
    if (nouvelle_largeur <= 0 || nouvelle_hauteur <= 0)
        return NULL;
    if (methode != INTERP_VOISIN && methode != INTERP_BILINEAIRE && methode != INTERP_BICUBIQUE)
        return NULL;

    dst = image_creer(nouvelle_largeur, nouvelle_hauteur, src->canaux);
    if (!dst)
        return NULL;

    for (y = 0; y < dst->hauteur; y++) {
        for (x = 0; x < dst->largeur; x++) {
            double sx = vers_source(x, dst->largeur, src->largeur);
            double sy = vers_source(y, dst->hauteur, src->hauteur);
            for (c = 0; c < src->canaux; c++) {
                uint8_t v;
                if (methode == INTERP_VOISIN) {
                    int nx = (int)(sx + 0.5);
                    int ny = (int)(sy + 0.5);
                    v = lire_canal(src, nx, ny, c);
                } else if (methode == INTERP_BILINEAIRE) {
                    v = bilineaire_canal(src, sx, sy, c);
                } else {
                    v = bicubique_canal(src, sx, sy, c);
                }
                dst->data[(y * dst->largeur + x) * dst->canaux + c] = v;
            }
        }
    }

    return dst;
}
