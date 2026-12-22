/*
 * test_croissance_regions.c : tests unitaires pour croissance_regions.
 */

#include "lot5.h"
#include "tdi_test.h"

int main(void)
{
    /*
     * Image 5×1 : [100, 105, 108, 200, 201]
     * Graine (0,0), tolérance 10 → les 3 premiers pixels (100,105,108)
     * sont dans la région (diff <= 10 par rapport à la graine 100).
     * Les deux derniers (200,201) sont hors région.
     */
    Image *src = image_creer(5, 1, 1);
    Image *dst = image_creer(5, 1, 1);
    CHECK(src != NULL && dst != NULL);

    src->data[0] = 100;
    src->data[1] = 105;
    src->data[2] = 108;
    src->data[3] = 200;
    src->data[4] = 201;

    CHECK(croissance_regions(src, dst, 0, 0, 10) == TDI_OK);
    CHECK(dst->data[0] == 255);
    CHECK(dst->data[1] == 255);
    CHECK(dst->data[2] == 255);
    CHECK(dst->data[3] == 0);
    CHECK(dst->data[4] == 0);

    /* Tolérance 0 : seul le pixel graine est dans la région */
    CHECK(croissance_regions(src, dst, 0, 0, 0) == TDI_OK);
    CHECK(dst->data[0] == 255);
    CHECK(dst->data[1] == 0);

    /* Tolérance 255 : tous les pixels rejoignent la région */
    CHECK(croissance_regions(src, dst, 0, 0, 255) == TDI_OK);
    for (int i = 0; i < 5; i++) CHECK(dst->data[i] == 255);

    /*
     * Image 3×3 : région homogène au centre.
     *  50  50  50
     *  50 100  50
     *  50  50  50
     * Graine (1,1) = 100, tolérance 10 → seul le centre.
     */
    Image *src2 = image_creer(3, 3, 1);
    Image *dst2 = image_creer(3, 3, 1);
    CHECK(src2 != NULL && dst2 != NULL);

    for (int i = 0; i < 9; i++) src2->data[i] = 50;
    src2->data[1 * 3 + 1] = 100; /* centre */

    CHECK(croissance_regions(src2, dst2, 1, 1, 10) == TDI_OK);
    CHECK(dst2->data[1 * 3 + 1] == 255); /* centre inclus */
    CHECK(dst2->data[0]          == 0);  /* coin exclu */
    CHECK(dst2->data[1]          == 0);  /* voisin direct exclu */

    /* Arguments invalides */
    CHECK(croissance_regions(NULL, dst, 0, 0, 10) == TDI_ERR_ARG);
    CHECK(croissance_regions(src,  NULL, 0, 0, 10) == TDI_ERR_ARG);
    CHECK(croissance_regions(src,  dst, -1, 0, 10) == TDI_ERR_ARG);
    CHECK(croissance_regions(src,  dst, 0, 5,  10) == TDI_ERR_ARG);

    image_liberer(src);
    image_liberer(dst);
    image_liberer(src2);
    image_liberer(dst2);

    return TDI_BILAN();
}
