#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(4, 1, 1);
    Image *dst;

    CHECK(src != NULL);
    src->data[0] = 0;
    src->data[1] = 16;
    src->data[2] = 32;
    src->data[3] = 48;

    dst = zoom_bicubique(src, 2);
    CHECK(dst != NULL);
    CHECK(dst->largeur == 8 && dst->hauteur == 2);

    /* Les pixels d'origine sont conserves aux positions paires. */
    CHECK(dst->data[0] == 0);
    CHECK(dst->data[2] == 16);
    CHECK(dst->data[4] == 32);
    CHECK(dst->data[6] == 48);

    /* Sur une rampe lineaire, le milieu doit rester proche de la moyenne. */
    CHECK(dst->data[3] >= 22 && dst->data[3] <= 26);

    image_liberer(dst);

    dst = zoom_bicubique(src, 1);
    CHECK(dst != NULL && dst->data[1] == 16 && dst->data[3] == 48);
    image_liberer(dst);

    CHECK(zoom_bicubique(src, 0) == NULL);
    CHECK(zoom_bicubique(NULL, 2) == NULL);

    image_liberer(src);
    return TDI_BILAN();
}
