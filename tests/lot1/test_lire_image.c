#include <stdio.h>
#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *img;
    Image *gris = image_creer(1, 1, 1);
    Image *couleur = image_creer(1, 1, 3);
    const char *pgm = "build/test_lire_image.pgm";
    const char *ppm = "build/test_lire_image.PPM";

    CHECK(gris != NULL && couleur != NULL);
    gris->data[0] = 77;
    couleur->data[0] = 1;
    couleur->data[1] = 2;
    couleur->data[2] = 3;

    CHECK(ecrire_pgm(pgm, gris) == TDI_OK);
    CHECK(ecrire_ppm(ppm, couleur) == TDI_OK);

    img = lire_image(pgm);
    CHECK(img != NULL);
    CHECK(img->canaux == 1 && img->data[0] == 77);
    image_liberer(img);

    /* L'extension en majuscules doit aussi etre reconnue. */
    img = lire_image(ppm);
    CHECK(img != NULL);
    CHECK(img->canaux == 3 && img->data[0] == 1 && img->data[2] == 3);
    image_liberer(img);

    CHECK(lire_image("photo.png") == NULL);
    CHECK(lire_image(NULL) == NULL);

    image_liberer(gris);
    image_liberer(couleur);
    remove(pgm);
    remove(ppm);
    return TDI_BILAN();
}
