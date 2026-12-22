#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(2, 2, 1);
    Image *dst;

    CHECK(src != NULL);
    /* Exemple du cours. */
    src->data[0] = 12; src->data[1] = 14;
    src->data[2] = 15; src->data[3] = 17;

    dst = zoom_plus_proche_voisin(src, 2);
    CHECK(dst != NULL);
    CHECK(dst->largeur == 4 && dst->hauteur == 4);
    CHECK(dst->data[0] == 12 && dst->data[1] == 12 && dst->data[2] == 14 && dst->data[3] == 14);
    CHECK(dst->data[4] == 12 && dst->data[5] == 12 && dst->data[6] == 14 && dst->data[7] == 14);
    CHECK(dst->data[8] == 15 && dst->data[9] == 15 && dst->data[10] == 17 && dst->data[11] == 17);
    CHECK(dst->data[12] == 15 && dst->data[13] == 15 && dst->data[14] == 17 && dst->data[15] == 17);
    image_liberer(dst);

    dst = zoom_plus_proche_voisin(src, 1);
    CHECK(dst != NULL && dst->data[0] == 12 && dst->data[3] == 17);
    image_liberer(dst);

    CHECK(zoom_plus_proche_voisin(src, 0) == NULL);
    CHECK(zoom_plus_proche_voisin(NULL, 2) == NULL);

    image_liberer(src);
    return TDI_BILAN();
}
