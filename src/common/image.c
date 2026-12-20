#include <stdlib.h>
#include "tdi.h"

Image *image_creer(int largeur, int hauteur, int canaux)
{
    if (largeur <= 0 || hauteur <= 0 || (canaux != 1 && canaux != 3))
        return NULL;
    Image *img = malloc(sizeof *img);
    if (!img)
        return NULL;
    img->largeur = largeur;
    img->hauteur = hauteur;
    img->canaux  = canaux;
    img->data    = calloc((size_t)largeur * (size_t)hauteur * (size_t)canaux, sizeof *img->data);
    if (!img->data) {
        free(img);
        return NULL;
    }
    return img;
}

void image_liberer(Image *img)
{
    if (!img)
        return;
    free(img->data);
    free(img);
}

ImageF *imagef_creer(int largeur, int hauteur)
{
    if (largeur <= 0 || hauteur <= 0)
        return NULL;
    ImageF *img = malloc(sizeof *img);
    if (!img)
        return NULL;
    img->largeur = largeur;
    img->hauteur = hauteur;
    img->data    = calloc((size_t)largeur * (size_t)hauteur, sizeof *img->data);
    if (!img->data) {
        free(img);
        return NULL;
    }
    return img;
}

void imagef_liberer(ImageF *img)
{
    if (!img)
        return;
    free(img->data);
    free(img);
}
