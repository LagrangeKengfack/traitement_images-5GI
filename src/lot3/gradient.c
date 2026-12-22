/*
 * gradient.c : opérateurs de dérivée et de gradient (cours C5).
 */
#include <math.h>
#include "lot3_interne.h"

/*
 * Applique un masque t x t (t impair) tel qu'il est écrit dans le cours : G(x, y) = somme M(i, j) . I(x + u, y + v).
 * convolution2d applique la formule du cours I(x - u, y - v), qui retourne le masque : on lui passe donc le
 * masque retourné, pour que le signe des dérivées soit celui du cours (Gx > 0 si l'intensité croît à droite).
 */
static ImageF *appliquer_masque(const Image *src, const double *masque, int t, TdiBord bord)
{
    ImageF *k = imagef_creer(t, t);
    if (!k)
        return NULL;
    for (int i = 0; i < t * t; i++)
        k->data[i] = masque[t * t - 1 - i];
    ImageF *g = convolution2d(src, k, bord);
    imagef_liberer(k);
    /* Avec le poids racine(2), une zone uniforme donne un résidu d'arrondi (~1e-14) au lieu de 0. Sur une image
       8 bits, un vrai gradient vaut au moins ~1e-4 avec ces masques : on peut ramener ces résidus à 0. */
    if (g)
        for (size_t i = 0; i < (size_t)g->largeur * g->hauteur; i++)
            if (fabs(g->data[i]) < 1e-9)
                g->data[i] = 0.0;
    return g;
}

/* Calcule les deux composantes d'un gradient avec les masques mx et my (t x t). */
static TdiStatus gradient_masques(const Image *src, const double *mx, const double *my, int t, TdiBord bord,
                                  ImageF **gx, ImageF **gy)
{
    if (!gx || !gy)
        return TDI_ERR_ARG;
    *gx = *gy = NULL;
    if (!lot3_gris_valide(src) || !lot3_bord_valide(bord))
        return TDI_ERR_ARG;
    *gx = appliquer_masque(src, mx, t, bord);
    *gy = appliquer_masque(src, my, t, bord);
    if (!*gx || !*gy) {
        imagef_liberer(*gx);
        imagef_liberer(*gy);
        *gx = *gy = NULL;
        return TDI_ERR_MEM;
    }
    return TDI_OK;
}

/* [-1 1] est complété en [0 -1 1] pour avoir un centre : Gx = I(x + 1) - I(x). */
static const double DERIVEE_X[9]    = { 0, 0, 0,   0, -1, 1,   0, 0, 0 };
static const double DERIVEE_Y[9]    = { 0, 0, 0,   0, -1, 0,   0, 1, 0 };
static const double DERIVEE_C_X[9]  = { 0, 0, 0,  -1,  0, 1,   0, 0, 0 };
static const double DERIVEE_C_Y[9]  = { 0, -1, 0,  0,  0, 0,   0, 1, 0 };

TdiStatus derivee_simple(const Image *src, int centree, TdiBord bord, ImageF **gx, ImageF **gy)
{
    return centree ? gradient_masques(src, DERIVEE_C_X, DERIVEE_C_Y, 3, bord, gx, gy)
                   : gradient_masques(src, DERIVEE_X, DERIVEE_Y, 3, bord, gx, gy);
}

/* Masques 2 x 2 de Roberts, placés en haut à gauche d'un 3 x 3 centré sur (x, y). */
static const double ROBERTS_1[9] = { 0, 0, 0,   0, 1, 0,   0, 0, -1 };
static const double ROBERTS_2[9] = { 0, 0, 0,   0, 0, 1,   0, -1, 0 };

TdiStatus roberts(const Image *src, TdiBord bord, ImageF **g1, ImageF **g2)
{
    return gradient_masques(src, ROBERTS_1, ROBERTS_2, 3, bord, g1, g2);
}

static const double PREWITT_X[9] = { -1, 0, 1,  -1, 0, 1,  -1, 0, 1 };
static const double PREWITT_Y[9] = { -1, -1, -1,  0, 0, 0,  1, 1, 1 };

TdiStatus prewitt(const Image *src, TdiBord bord, ImageF **gx, ImageF **gy)
{
    return gradient_masques(src, PREWITT_X, PREWITT_Y, 3, bord, gx, gy);
}

static const double SOBEL_X[9] = { -1, 0, 1,  -2, 0, 2,  -1, 0, 1 };
static const double SOBEL_Y[9] = { -1, -2, -1,  0, 0, 0,  1, 2, 1 };

TdiStatus sobel(const Image *src, TdiBord bord, ImageF **gx, ImageF **gy)
{
    return gradient_masques(src, SOBEL_X, SOBEL_Y, 3, bord, gx, gy);
}

#define RACINE_2 1.41421356237309504880
static const double ISO_X[9] = { -1, 0, 1,  -RACINE_2, 0, RACINE_2,  -1, 0, 1 };
static const double ISO_Y[9] = { -1, -RACINE_2, -1,  0, 0, 0,  1, RACINE_2, 1 };

TdiStatus isotropique(const Image *src, TdiBord bord, ImageF **gx, ImageF **gy)
{
    return gradient_masques(src, ISO_X, ISO_Y, 3, bord, gx, gy);
}

/* Deux images flottantes valides et de mêmes dimensions. */
static int memes_dimensions(const ImageF *a, const ImageF *b)
{
    return lot3_imagef_valide(a) && lot3_imagef_valide(b) && a->largeur == b->largeur && a->hauteur == b->hauteur;
}

ImageF *norme_gradient(const ImageF *gx, const ImageF *gy, int approximation)
{
    if (!memes_dimensions(gx, gy))
        return NULL;
    ImageF *n = imagef_creer(gx->largeur, gx->hauteur);
    if (!n)
        return NULL;
    for (size_t i = 0; i < (size_t)gx->largeur * gx->hauteur; i++) {
        double a = gx->data[i], b = gy->data[i];
        n->data[i] = approximation ? fabs(a) + fabs(b) : sqrt(a * a + b * b);
    }
    return n;
}

ImageF *direction_gradient(const ImageF *gx, const ImageF *gy)
{
    if (!memes_dimensions(gx, gy))
        return NULL;
    ImageF *d = imagef_creer(gx->largeur, gx->hauteur);
    if (!d)
        return NULL;
    for (size_t i = 0; i < (size_t)gx->largeur * gx->hauteur; i++)
        d->data[i] = atan2(gy->data[i], gx->data[i]);
    return d;
}

Image *seuiller_gradient(const ImageF *norme, double seuil)
{
    if (!lot3_imagef_valide(norme))
        return NULL;
    Image *b = image_creer(norme->largeur, norme->hauteur, 1);
    if (!b)
        return NULL;
    for (size_t i = 0; i < (size_t)norme->largeur * norme->hauteur; i++)
        b->data[i] = norme->data[i] > seuil ? 255 : 0;
    return b;
}
