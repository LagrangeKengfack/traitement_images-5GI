/*
 * test_etiquetage.c : tests unitaires pour etiquetage.
 */

#include "lot5.h"
#include "tdi_test.h"

int main(void)
{
    int nb;

    /* ---- Image entièrement fond → 0 composante ---- */
    Image *src = image_creer(3, 3, 1);
    Image *dst = image_creer(3, 3, 1);
    CHECK(src != NULL && dst != NULL);

    /* tous les pixels à 0 */
    CHECK(etiquetage(src, dst, &nb) == TDI_OK);
    CHECK(nb == 0);
    for (int i = 0; i < 9; i++) CHECK(dst->data[i] == 0);

    /* ---- Image avec un seul objet connexe ---- */
    /*  0 1 0
     *  0 1 0
     *  0 1 0   → 1 composante */
    src->data[1] = 255;
    src->data[4] = 255;
    src->data[7] = 255;

    CHECK(etiquetage(src, dst, &nb) == TDI_OK);
    CHECK(nb == 1);
    CHECK(dst->data[1] == dst->data[4]);
    CHECK(dst->data[4] == dst->data[7]);
    CHECK(dst->data[0] == 0);

    /* ---- Image avec deux composantes distinctes ---- */
    /*  1 0 1
     *  0 0 0
     *  0 0 0   → 2 composantes (coins NE et NO isolés) */
    for (int i = 0; i < 9; i++) src->data[i] = 0;
    src->data[0] = 255; /* (0,0) */
    src->data[2] = 255; /* (2,0) */

    CHECK(etiquetage(src, dst, &nb) == TDI_OK);
    CHECK(nb == 2);
    CHECK(dst->data[0] != 0);
    CHECK(dst->data[2] != 0);
    CHECK(dst->data[0] != dst->data[2]); /* labels différents */
    CHECK(dst->data[1] == 0);            /* fond entre les deux */

    /* ---- Composantes qui se touchent en diagonale (4-connexité → 2 objets) ---- */
    /*  1 0
     *  0 1   → 2 composantes en 4-connexité */
    Image *src2 = image_creer(2, 2, 1);
    Image *dst2 = image_creer(2, 2, 1);
    CHECK(src2 != NULL && dst2 != NULL);

    src2->data[0] = 255; /* (0,0) */
    src2->data[3] = 255; /* (1,1) */

    CHECK(etiquetage(src2, dst2, &nb) == TDI_OK);
    CHECK(nb == 2);
    CHECK(dst2->data[0] != dst2->data[3]);

    /* ---- Image entièrement objet → 1 composante ---- */
    for (int i = 0; i < 4; i++) src2->data[i] = 255;
    CHECK(etiquetage(src2, dst2, &nb) == TDI_OK);
    CHECK(nb == 1);
    CHECK(dst2->data[0] == dst2->data[3]);

    /* ---- Arguments invalides ---- */
    CHECK(etiquetage(NULL, dst, &nb) == TDI_ERR_ARG);
    CHECK(etiquetage(src,  NULL, &nb) == TDI_ERR_ARG);
    CHECK(etiquetage(src,  dst, NULL) == TDI_ERR_ARG);

    Image *rgb = image_creer(3, 3, 3);
    CHECK(rgb != NULL);
    CHECK(etiquetage(rgb, dst, &nb) == TDI_ERR_ARG);
    image_liberer(rgb);

    image_liberer(src);
    image_liberer(dst);
    image_liberer(src2);
    image_liberer(dst2);

    return TDI_BILAN();
}
