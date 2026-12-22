#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(2, 2, 1);
    Image *dst;

    CHECK(src != NULL);
    src->data[0] = 0;   src->data[1] = 100;
    src->data[2] = 0;   src->data[3] = 100;

    dst = zoom_bilineaire(src, 2);
    CHECK(dst != NULL);
    CHECK(dst->largeur == 4 && dst->hauteur == 4);

    /* Les pixels d'origine restent en place (coordonnees paires). */
    CHECK(dst->data[0] == 0);
    CHECK(dst->data[2] == 100);

    /* Au milieu de 0 et 100, la bilineaire donne 50. */
    CHECK(dst->data[1] == 50);

    image_liberer(dst);

    dst = zoom_bilineaire(src, 1);
    CHECK(dst != NULL && dst->data[0] == 0 && dst->data[1] == 100);
    image_liberer(dst);

    CHECK(zoom_bilineaire(src, 0) == NULL);
    CHECK(zoom_bilineaire(NULL, 2) == NULL);

    image_liberer(src);
    return TDI_BILAN();
}
