#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(4, 1, 3);
    Image *gris;
    Image *deja_gris = image_creer(1, 1, 1);

    CHECK(src != NULL);
    /* Rouge, vert, bleu, blanc. */
    src->data[0] = 255; src->data[1] = 0;   src->data[2] = 0;
    src->data[3] = 0;   src->data[4] = 255; src->data[5] = 0;
    src->data[6] = 0;   src->data[7] = 0;   src->data[8] = 255;
    src->data[9] = 255; src->data[10] = 255; src->data[11] = 255;

    gris = rgb_vers_gris(src);
    CHECK(gris != NULL);
    CHECK(gris->canaux == 1 && gris->largeur == 4 && gris->hauteur == 1);
    CHECK(gris->data[0] == 76);   /* 0.299 * 255 arrondi */
    CHECK(gris->data[1] == 150);  /* 0.587 * 255 arrondi */
    CHECK(gris->data[2] == 29);   /* 0.114 * 255 arrondi */
    CHECK(gris->data[3] == 255);
    image_liberer(gris);

    CHECK(rgb_vers_gris(deja_gris) == NULL);
    CHECK(rgb_vers_gris(NULL) == NULL);

    image_liberer(src);
    image_liberer(deja_gris);
    return TDI_BILAN();
}
