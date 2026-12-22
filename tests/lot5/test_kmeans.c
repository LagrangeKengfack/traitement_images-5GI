/*
 * test_kmeans.c : tests unitaires pour kmeans.
 */

#include "lot5.h"
#include "tdi_test.h"

int main(void)
{
    /* ---- k=2 sur image bimodale ---- */
    /* Pixels : 4 × valeur 10, 4 × valeur 240.
     * Avec k=2, les deux groupes doivent former deux classes séparées.
     * Classe 0 → label 0 → dst=0, classe 1 → label 1 → dst=255. */
    Image *src = image_creer(4, 2, 1);
    Image *dst = image_creer(4, 2, 1);
    CHECK(src != NULL && dst != NULL);

    for (int i = 0; i < 4; i++) src->data[i] = 10;
    for (int i = 4; i < 8; i++) src->data[i] = 240;

    CHECK(kmeans(src, dst, 2, 100) == TDI_OK);

    /* Les deux groupes doivent recevoir des labels différents. */
    CHECK(dst->data[0] == dst->data[1]);   /* même label dans le groupe sombre */
    CHECK(dst->data[4] == dst->data[5]);   /* même label dans le groupe clair */
    CHECK(dst->data[0] != dst->data[4]);   /* les deux groupes ont des labels distincts */

    /* ---- k=1 : tous les pixels reçoivent 0 ---- */
    CHECK(kmeans(src, dst, 1, 10) == TDI_OK);
    for (int i = 0; i < 8; i++) CHECK(dst->data[i] == 0);

    /* ---- k=3 : trois classes équidistantes ---- */
    Image *src3 = image_creer(3, 1, 1);
    Image *dst3 = image_creer(3, 1, 1);
    CHECK(src3 != NULL && dst3 != NULL);

    src3->data[0] = 0;
    src3->data[1] = 128;
    src3->data[2] = 255;

    CHECK(kmeans(src3, dst3, 3, 100) == TDI_OK);
    /* Chaque pixel doit tomber dans une classe différente. */
    CHECK(dst3->data[0] != dst3->data[1]);
    CHECK(dst3->data[1] != dst3->data[2]);
    CHECK(dst3->data[0] != dst3->data[2]);

    /* ---- Arguments invalides ---- */
    CHECK(kmeans(NULL, dst, 2, 10)  == TDI_ERR_ARG);
    CHECK(kmeans(src, NULL, 2, 10)  == TDI_ERR_ARG);
    CHECK(kmeans(src, dst, 0, 10)   == TDI_ERR_ARG);
    CHECK(kmeans(src, dst, 2, 0)    == TDI_ERR_ARG);

    Image *rgb = image_creer(4, 2, 3);
    CHECK(rgb != NULL);
    CHECK(kmeans(rgb, dst, 2, 10) == TDI_ERR_ARG);
    image_liberer(rgb);

    image_liberer(src);
    image_liberer(dst);
    image_liberer(src3);
    image_liberer(dst3);

    return TDI_BILAN();
}
