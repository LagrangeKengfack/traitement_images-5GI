/*
 * test_statistiques.c : tests unitaires des 4 fonctions de statistiques du lot 2
 * avec exemples d'entrées/sorties vérifiables à la main.
 */
#include "lot2.h"
#include "tdi_test.h"

static void tester_image_exemple(void)
{
    /*
     * Image 2x2 en niveaux de gris :
     *   [ 10  20 ]
     *   [ 30  60 ]
     *   - luminance = (10 + 20 + 30 + 60) / 4 = 30.0
     *   - écarts à la moyenne : -20, -10, 0, +30
     *     variance = (400 + 100 + 0 + 900) / 4 = 350.0
     *     contraste_ecart_type = sqrt(350.0) ≈ 18.708286933869708
     *   - dynamique = [10, 60]
     *   - contraste_min_max = (60 - 10) / (60 + 10) = 50 / 70 ≈ 0.7142857142857143
     */
    Image *img = image_creer(2, 2, 1);
    CHECK(img != NULL);
    img->data[0] = 10;
    img->data[1] = 20;
    img->data[2] = 30;
    img->data[3] = 60;

    CHECK_NEAR(luminance(img), 30.0, 1e-12);
    CHECK_NEAR(contraste_ecart_type(img), sqrt(350.0), 1e-12);

    uint8_t vmin = 0;
    uint8_t vmax = 0;
    CHECK(dynamique(img, &vmin, &vmax) == TDI_OK);
    CHECK(vmin == 10);
    CHECK(vmax == 60);

    CHECK_NEAR(contraste_min_max(img), 50.0 / 70.0, 1e-12);

    image_liberer(img);
}

static void tester_cas_limites(void)
{
    /* Image constante à 120 : luminance = 120, écart-type = 0, min = max = 120, C = 0. */
    Image *cst = image_creer(3, 2, 1);
    CHECK(cst != NULL);
    for (int i = 0; i < 6; i++)
        cst->data[i] = 120;

    CHECK_NEAR(luminance(cst), 120.0, 1e-12);
    CHECK_NEAR(contraste_ecart_type(cst), 0.0, 1e-12);
    CHECK_NEAR(contraste_min_max(cst), 0.0, 1e-12);

    uint8_t vmin = 0;
    uint8_t vmax = 0;
    CHECK(dynamique(cst, &vmin, &vmax) == TDI_OK);
    CHECK(vmin == 120 && vmax == 120);
    image_liberer(cst);

    /* Image entièrement noire (max + min == 0) : pas de division par zéro -> C = 0. */
    Image *noire = image_creer(2, 2, 1);
    CHECK(noire != NULL);
    CHECK_NEAR(luminance(noire), 0.0, 1e-12);
    CHECK_NEAR(contraste_ecart_type(noire), 0.0, 1e-12);
    CHECK_NEAR(contraste_min_max(noire), 0.0, 1e-12);
    CHECK(dynamique(noire, &vmin, &vmax) == TDI_OK);
    CHECK(vmin == 0 && vmax == 0);
    image_liberer(noire);

    /* Image RVB 2x1 : {0, 50, 100, 150, 200, 250}. */
    Image *rgb = image_creer(2, 1, 3);
    CHECK(rgb != NULL);
    rgb->data[0] = 0;   rgb->data[1] = 50;  rgb->data[2] = 100;
    rgb->data[3] = 150; rgb->data[4] = 200; rgb->data[5] = 250;

    CHECK_NEAR(luminance(rgb), 125.0, 1e-12);
    CHECK(dynamique(rgb, &vmin, &vmax) == TDI_OK);
    CHECK(vmin == 0 && vmax == 250);
    CHECK_NEAR(contraste_min_max(rgb), 1.0, 1e-12);

    /* Cas d'erreur. */
    CHECK(luminance(NULL) < 0.0);
    CHECK(contraste_ecart_type(NULL) < 0.0);
    CHECK(contraste_min_max(NULL) < 0.0);
    CHECK(dynamique(NULL, &vmin, &vmax) == TDI_ERR_ARG);
    CHECK(dynamique(rgb, NULL, &vmax) == TDI_ERR_ARG);
    image_liberer(rgb);
    Image invalide = { 0, 2, 1, NULL };
    CHECK(luminance(&invalide) < 0.0);
    CHECK(dynamique(&invalide, &vmin, &vmax) == TDI_ERR_ARG);
    uint8_t tampon = 0;
    Image dim_inv = { -1, 2, 1, &tampon };
    CHECK(dynamique(&dim_inv, &vmin, &vmax) == TDI_ERR_DIM);
    CHECK(luminance(&dim_inv) < 0.0);
    CHECK(contraste_ecart_type(&dim_inv) < 0.0);
    CHECK(contraste_min_max(&dim_inv) < 0.0);
}

int main(void)
{
    tester_image_exemple();
    tester_cas_limites();
    return TDI_BILAN();
}
