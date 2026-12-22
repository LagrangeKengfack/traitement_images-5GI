/*
 * gradient.c : opérateurs de dérivée et de gradient (cours C5).
 */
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
