#include <stdio.h>
#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *gris = image_creer(2, 1, 1);
    Image *couleur = image_creer(1, 1, 3);
    Image *lu;
    const char *pgm = "build/test_ecrire_image.pgm";
    const char *ppm = "build/test_ecrire_image.ppm";

    CHECK(gris != NULL && couleur != NULL);
    gris->data[0] = 9;
    gris->data[1] = 8;
    couleur->data[0] = 10;
    couleur->data[1] = 20;
    couleur->data[2] = 30;

    CHECK(ecrire_image(pgm, gris) == TDI_OK);
    lu = lire_image(pgm);
    CHECK(lu != NULL && lu->data[0] == 9 && lu->data[1] == 8);
    image_liberer(lu);

    CHECK(ecrire_image(ppm, couleur) == TDI_OK);
    lu = lire_image(ppm);
    CHECK(lu != NULL && lu->data[0] == 10 && lu->data[1] == 20 && lu->data[2] == 30);
    image_liberer(lu);

    CHECK(ecrire_image("sortie.jpg", gris) == TDI_ERR_ARG);
    CHECK(ecrire_image(NULL, gris) == TDI_ERR_ARG);
    CHECK(ecrire_image(pgm, NULL) == TDI_ERR_ARG);

    image_liberer(gris);
    image_liberer(couleur);
    remove(pgm);
    remove(ppm);
    return TDI_BILAN();
}
