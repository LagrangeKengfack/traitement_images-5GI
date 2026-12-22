/*
 * lot3_interne.h : petites vérifications et conversion partagées par les fichiers du lot 3.
 * Non exporté : seuls les fichiers de src/lot3/ l'incluent.
 */
#ifndef LOT3_INTERNE_H
#define LOT3_INTERNE_H

#include "lot3.h"

/* Image 8 bits à 1 canal, correctement allouée. */
static inline int lot3_gris_valide(const Image *img)
{
    return img && img->data && img->largeur > 0 && img->hauteur > 0 && img->canaux == 1;
}

/* Image flottante (ou noyau) correctement allouée. */
static inline int lot3_imagef_valide(const ImageF *img)
{
    return img && img->data && img->largeur > 0 && img->hauteur > 0;
}

static inline int lot3_bord_valide(TdiBord bord)
{
    return bord == BORD_ZERO || bord == BORD_MIROIR || bord == BORD_REPLIQUE;
}

/* Image flottante -> Image 1 canal : arrondi au plus proche, écrêtage à [0, 255]. NULL en cas d'erreur. */
Image *lot3_vers_image(const ImageF *f);

#endif /* LOT3_INTERNE_H */
