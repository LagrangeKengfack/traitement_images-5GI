/*
 * convolution.c : gestion des bords (pad), convolution 2D et convolution partielle (cours C3, d.4-14).
 */
#include <limits.h>
#include <math.h>
#include "lot3_interne.h"

/* Somme en dessous de laquelle un noyau est considéré de somme nulle (masques de dérivée). */
#define SOMME_NULLE 1e-12

/*
 * Ramène l'indice i (éventuellement hors de [0, n - 1]) dans l'image selon la règle de bord.
 * Retourne -1 pour un pixel nul (BORD_ZERO hors image).
 */
static int indice_bord(int i, int n, TdiBord bord)
{
    if (i >= 0 && i < n)
        return i;
    if (bord == BORD_ZERO)
        return -1;
    if (bord == BORD_REPLIQUE)
        return i < 0 ? 0 : n - 1;
    /* Miroir sans répéter le bord : f(-x) = f(x) et f(n - 1 + k) = f(n - 1 - k). La réflexion est
       périodique de période 2(n - 1), ce qui gère aussi une marge plus grande que l'image. */
    if (n == 1)
        return 0;
    int p = 2 * (n - 1);
    i %= p;
    if (i < 0)
        i += p;
    return i < n ? i : p - i;
}

Image *pad(const Image *src, int marge, TdiBord bord)
{
    if (!src || !src->data || src->largeur <= 0 || src->hauteur <= 0
        || (src->canaux != 1 && src->canaux != 3) || !lot3_bord_valide(bord) || marge < 0
        || marge > (INT_MAX - src->largeur) / 2 || marge > (INT_MAX - src->hauteur) / 2)
        return NULL;

    int w = src->largeur, h = src->hauteur, c = src->canaux;
    Image *dst = image_creer(w + 2 * marge, h + 2 * marge, c);
    if (!dst)
        return NULL;

    for (int y = 0; y < dst->hauteur; y++) {
        int sy = indice_bord(y - marge, h, bord);
        for (int x = 0; x < dst->largeur; x++) {
            int sx = indice_bord(x - marge, w, bord);
            if (sx < 0 || sy < 0)
                continue;                       /* BORD_ZERO : le pixel reste à 0 */
            for (int k = 0; k < c; k++)
                dst->data[((size_t)y * dst->largeur + x) * c + k] = src->data[((size_t)sy * w + sx) * c + k];
        }
    }
    return dst;
}

/* Somme de tous les coefficients du noyau. */
static double somme_noyau(const ImageF *noyau)
{
    double s = 0.0;
    for (size_t i = 0; i < (size_t)noyau->largeur * noyau->hauteur; i++)
        s += noyau->data[i];
    return s;
}

ImageF *convolution2d(const Image *src, const ImageF *noyau, TdiBord bord)
{
    if (!lot3_gris_valide(src) || !lot3_imagef_valide(noyau) || !lot3_bord_valide(bord))
        return NULL;

    int w = src->largeur, h = src->hauteur;
    int kw = noyau->largeur, kh = noyau->hauteur;
    int cx = (kw - 1) / 2, cy = (kh - 1) / 2;
    int m = kw > kh ? kw : kh;                  /* marge suffisante pour tout décalage du noyau */

    Image *p = pad(src, m, bord);
    ImageF *dst = imagef_creer(w, h);
    if (!p || !dst) {
        image_liberer(p);
        imagef_liberer(dst);
        return NULL;
    }

    double s = somme_noyau(noyau);
    double div = fabs(s) > SOMME_NULLE ? s : 1.0;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            double acc = 0.0;
            for (int j = 0; j < kh; j++) {
                int v = j - cy;
                for (int i = 0; i < kw; i++) {
                    int u = i - cx;
                    /* I(x - u, y - v), lu dans l'image agrandie (décalée de m) */
                    acc += p->data[(size_t)(y - v + m) * p->largeur + (x - u + m)] * noyau->data[(size_t)j * kw + i];
                }
            }
            dst->data[(size_t)y * w + x] = acc / div;
        }
    }
    image_liberer(p);
    return dst;
}

ImageF *convolution_partielle(const Image *src, const ImageF *noyau)
{
    if (!lot3_gris_valide(src) || !lot3_imagef_valide(noyau))
        return NULL;

    int w = src->largeur, h = src->hauteur;
    int kw = noyau->largeur, kh = noyau->hauteur;
    int cx = (kw - 1) / 2, cy = (kh - 1) / 2;
    int normaliser = fabs(somme_noyau(noyau)) > SOMME_NULLE;

    ImageF *dst = imagef_creer(w, h);
    if (!dst)
        return NULL;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            double acc = 0.0, s = 0.0;
            for (int j = 0; j < kh; j++) {
                int sy = y - (j - cy);
                if (sy < 0 || sy >= h)
                    continue;
                for (int i = 0; i < kw; i++) {
                    int sx = x - (i - cx);
                    if (sx < 0 || sx >= w)
                        continue;
                    double k = noyau->data[(size_t)j * kw + i];
                    acc += src->data[(size_t)sy * w + sx] * k;
                    s += k;
                }
            }
            if (normaliser)
                acc = fabs(s) > SOMME_NULLE ? acc / s : 0.0;
            dst->data[(size_t)y * w + x] = acc;
        }
    }
    return dst;
}

Image *lot3_vers_image(const ImageF *f)
{
    if (!lot3_imagef_valide(f))
        return NULL;
    Image *dst = image_creer(f->largeur, f->hauteur, 1);
    if (!dst)
        return NULL;
    for (size_t i = 0; i < (size_t)f->largeur * f->hauteur; i++) {
        double v = f->data[i];
        dst->data[i] = !(v > 0.0) ? 0 : v >= 255.0 ? 255 : (uint8_t)floor(v + 0.5); /* NaN -> 0 */
    }
    return dst;
}
