/*
 * rehaussement.c : filtre passe-haut et accentuation (cours C3 d.15, C4 d.26-31).
 */
#include "lot3_interne.h"

static const double MASQUE_PASSE_HAUT[9] = {
    -1, -1, -1,
    -1,  8, -1,
    -1, -1, -1
};

ImageF *filtre_passe_haut(const Image *src, TdiBord bord)
{
    ImageF *k = imagef_creer(3, 3);
    if (!k)
        return NULL;
    for (int i = 0; i < 9; i++)
        k->data[i] = MASQUE_PASSE_HAUT[i];
    ImageF *dst = convolution2d(src, k, bord); /* somme nulle : pas de division */
    imagef_liberer(k);
    return dst;
}

Image *accentuation_unsharp(const Image *src, TdiBord bord)
{
    ImageF *hp = filtre_passe_haut(src, bord);
    if (!hp)
        return NULL;
    for (size_t i = 0; i < (size_t)hp->largeur * hp->hauteur; i++)
        hp->data[i] += src->data[i];            /* originale + passe-haut */
    Image *dst = lot3_vers_image(hp);
    imagef_liberer(hp);
    return dst;
}
