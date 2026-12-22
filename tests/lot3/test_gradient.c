#include "lot3.h"
#include "tdi_test.h"

/* Rampe horizontale 5 x 3 : chaque ligne vaut [0 10 20 30 40]. */
static Image *rampe(void)
{
    Image *img = image_creer(5, 3, 1);
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 5; x++)
            img->data[y * 5 + x] = (uint8_t)(10 * x);
    return img;
}

static void test_derivee_simple(void)
{
    Image *img = rampe();
    ImageF *gx = NULL, *gy = NULL;

    /* [-1 1] : Gx = I(x + 1) - I(x) ; au bord droit, le pixel répliqué donne 0. */
    CHECK(derivee_simple(img, 0, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    CHECK(gx != NULL && gy != NULL);
    if (gx && gy) {
        const double ax[5] = { 10, 10, 10, 10, 0 };
        for (int y = 0; y < 3; y++)
            for (int x = 0; x < 5; x++) {
                CHECK_NEAR(gx->data[y * 5 + x], ax[x], 1e-9);
                CHECK_NEAR(gy->data[y * 5 + x], 0.0, 1e-9);   /* colonnes constantes */
            }
    }
    imagef_liberer(gx);
    imagef_liberer(gy);

    /* [-1 0 1] : Gx = I(x + 1) - I(x - 1). */
    CHECK(derivee_simple(img, 1, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    if (gx && gy) {
        const double ax[5] = { 10, 20, 20, 20, 10 };
        for (int x = 0; x < 5; x++)
            CHECK_NEAR(gx->data[1 * 5 + x], ax[x], 1e-9);
        CHECK_NEAR(gy->data[1 * 5 + 2], 0.0, 1e-9);
    }
    imagef_liberer(gx);
    imagef_liberer(gy);
    image_liberer(img);

    /* Rampe verticale : Gy > 0 vers le bas. */
    Image *v = image_creer(3, 4, 1);
    for (int y = 0; y < 4; y++)
        for (int x = 0; x < 3; x++)
            v->data[y * 3 + x] = (uint8_t)(5 * y);
    CHECK(derivee_simple(v, 0, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    if (gx && gy) {
        CHECK_NEAR(gy->data[0 * 3 + 1], 5.0, 1e-9);
        CHECK_NEAR(gx->data[1 * 3 + 1], 0.0, 1e-9);
    }
    imagef_liberer(gx);
    imagef_liberer(gy);
    image_liberer(v);

    CHECK(derivee_simple(NULL, 0, BORD_ZERO, &gx, &gy) == TDI_ERR_ARG);
    CHECK(gx == NULL && gy == NULL);
    CHECK(derivee_simple(NULL, 0, BORD_ZERO, NULL, &gy) == TDI_ERR_ARG);
}

int main(void)
{
    test_derivee_simple();
    return TDI_BILAN();
}
