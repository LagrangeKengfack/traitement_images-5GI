/*
 * transformations.c : implémentation des transformations ponctuelles du lot 2
 * (chapitre 2 du cours de traitement d'images).
 */
#include "lot2.h"

/* Vérifie la validité structurelle d'une image (dimensions et canaux). */
static int image_valide(const Image *img)
{
    return img != NULL &&
           img->data != NULL &&
           img->largeur > 0 &&
           img->hauteur > 0 &&
           (img->canaux == 1 || img->canaux == 3);
}

Image *appliquer_lut(const Image *img, const uint8_t lut[TDI_NIVEAUX_GRIS])
{
    if (!image_valide(img) || !lut)
        return NULL;

    Image *out = image_creer(img->largeur, img->hauteur, img->canaux);
    if (!out)
        return NULL;

    size_t total = (size_t)img->largeur * (size_t)img->hauteur * (size_t)img->canaux;
    for (size_t i = 0; i < total; i++)
        out->data[i] = lut[img->data[i]];

    return out;
}
