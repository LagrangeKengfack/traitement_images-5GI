/*
 * test_transformations.c : tests unitaires des transformations ponctuelles du lot 2
 * avec exemples d'entrées/sorties vérifiables à la main.
 */
#include "lot2.h"
#include "tdi_test.h"

static void tester_appliquer_lut(void)
{
    /* LUT d'inversion : LUT[k] = 255 - k. */
    uint8_t lut_inv[TDI_NIVEAUX_GRIS];
    for (int k = 0; k < TDI_NIVEAUX_GRIS; k++)
        lut_inv[k] = (uint8_t)(255 - k);

    /*
     * Image 2x2 en niveaux de gris :
     *   [   0  100 ]   ->   [ 255  155 ]
     *   [ 200  255 ]   ->   [  55    0 ]
     */
    Image *img = image_creer(2, 2, 1);
    CHECK(img != NULL);
    img->data[0] = 0;
    img->data[1] = 100;
    img->data[2] = 200;
    img->data[3] = 255;

    Image *res = appliquer_lut(img, lut_inv);
    CHECK(res != NULL);
    CHECK(res->largeur == 2 && res->hauteur == 2 && res->canaux == 1);
    CHECK(res->data[0] == 255);
    CHECK(res->data[1] == 155);
    CHECK(res->data[2] == 55);
    CHECK(res->data[3] == 0);
    /* L'image source ne doit pas être modifiée. */
    CHECK(img->data[0] == 0 && img->data[3] == 255);
    image_liberer(res);

    /* LUT identité sur une image couleur 2x1. */
    uint8_t lut_id[TDI_NIVEAUX_GRIS];
    for (int k = 0; k < TDI_NIVEAUX_GRIS; k++)
        lut_id[k] = (uint8_t)k;

    Image *rgb = image_creer(2, 1, 3);
    CHECK(rgb != NULL);
    for (int i = 0; i < 6; i++)
        rgb->data[i] = (uint8_t)(i * 40);

    Image *res_rgb = appliquer_lut(rgb, lut_id);
    CHECK(res_rgb != NULL);
    CHECK(res_rgb->canaux == 3);
    for (int i = 0; i < 6; i++)
        CHECK(res_rgb->data[i] == rgb->data[i]);
    image_liberer(res_rgb);
    image_liberer(rgb);

    /* Cas d'erreur. */
    CHECK(appliquer_lut(NULL, lut_inv) == NULL);
    CHECK(appliquer_lut(img, NULL) == NULL);
    Image dim_inv = { 0, 2, 1, img->data };
    CHECK(appliquer_lut(&dim_inv, lut_inv) == NULL);

    image_liberer(img);
}

int main(void)
{
    tester_appliquer_lut();
    return TDI_BILAN();
}
