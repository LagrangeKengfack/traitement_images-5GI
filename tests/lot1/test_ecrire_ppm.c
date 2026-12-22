#include <stdio.h>
#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(1, 2, 3);
    Image *lu;
    Image *gris = image_creer(1, 1, 1);
    const char *chemin = "build/test_ecrire_ppm.ppm";

    CHECK(src != NULL);
    /* Pixel (0,0) = rouge, pixel (0,1) = bleu. */
    src->data[0] = 255; src->data[1] = 0;   src->data[2] = 0;
    src->data[3] = 0;   src->data[4] = 0;   src->data[5] = 255;

    CHECK(ecrire_ppm(chemin, src) == TDI_OK);

    lu = lire_ppm(chemin);
    CHECK(lu != NULL);
    CHECK(lu->largeur == 1 && lu->hauteur == 2 && lu->canaux == 3);
    CHECK(lu->data[0] == 255 && lu->data[1] == 0 && lu->data[2] == 0);
    CHECK(lu->data[3] == 0 && lu->data[4] == 0 && lu->data[5] == 255);
    image_liberer(lu);

    CHECK(ecrire_ppm(chemin, gris) == TDI_ERR_ARG);
    CHECK(ecrire_ppm(NULL, src) == TDI_ERR_ARG);
    CHECK(ecrire_ppm(chemin, NULL) == TDI_ERR_ARG);

    image_liberer(src);
    image_liberer(gris);
    remove(chemin);
    return TDI_BILAN();
}
