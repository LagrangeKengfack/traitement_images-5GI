#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(4, 1, 1);
    Image *dst;

    CHECK(src != NULL);
    src->data[0] = 0;
    src->data[1] = 80;
    src->data[2] = 180;
    src->data[3] = 255;

    /* 1 bit : seulement 0 ou 255. */
    dst = quantifier(src, 1);
    CHECK(dst != NULL);
    CHECK(dst->data[0] == 0);
    CHECK(dst->data[1] == 0);
    CHECK(dst->data[2] == 255);
    CHECK(dst->data[3] == 255);
    image_liberer(dst);

    /* 8 bits : l'image ne change pas. */
    dst = quantifier(src, 8);
    CHECK(dst != NULL);
    CHECK(dst->data[0] == 0 && dst->data[1] == 80);
    CHECK(dst->data[2] == 180 && dst->data[3] == 255);
    image_liberer(dst);

    CHECK(quantifier(src, 0) == NULL);
    CHECK(quantifier(src, 9) == NULL);
    CHECK(quantifier(NULL, 2) == NULL);

    image_liberer(src);
    return TDI_BILAN();
}
