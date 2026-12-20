#include <math.h>
#include <stdlib.h>
#include "lot4.h"
#include "tdi_test.h"

#define PI 3.14159265358979323846

/* Generateur pseudo-aleatoire deterministe (tests reproductibles). */
static double alea(void)
{
    static unsigned long s = 12345UL;
    s = (s * 1103515245UL + 12345UL) & 0x7fffffffUL;
    return (double)s / (double)0x7fffffffUL;
}

static void test_fft1d_valeurs_connues(void)
{
    /* TF de [1 2 3 4] = [10, -2+2i, -2, -2-2i] */
    double re[4] = {1, 2, 3, 4}, im[4] = {0, 0, 0, 0};
    CHECK(fft1d(re, im, 4) == TDI_OK);
    CHECK_NEAR(re[0], 10, 1e-9); CHECK_NEAR(im[0], 0, 1e-9);
    CHECK_NEAR(re[1], -2, 1e-9); CHECK_NEAR(im[1], 2, 1e-9);
    CHECK_NEAR(re[2], -2, 1e-9); CHECK_NEAR(im[2], 0, 1e-9);
    CHECK_NEAR(re[3], -2, 1e-9); CHECK_NEAR(im[3], -2, 1e-9);
}

static void test_fft1d_impulsion(void)
{
    /* La TF d'une impulsion en 0 est constante egale a 1. */
    double re[8] = {1, 0, 0, 0, 0, 0, 0, 0}, im[8] = {0};
    CHECK(fft1d(re, im, 8) == TDI_OK);
    for (int i = 0; i < 8; i++) {
        CHECK_NEAR(re[i], 1, 1e-9);
        CHECK_NEAR(im[i], 0, 1e-9);
    }
}

static void test_ifft1d_aller_retour(void)
{
    double re[16], im[16], re0[16], im0[16];
    for (int i = 0; i < 16; i++) { re[i] = re0[i] = alea() * 255; im[i] = im0[i] = alea() * 10; }
    CHECK(fft1d(re, im, 16) == TDI_OK);
    CHECK(ifft1d(re, im, 16) == TDI_OK);
    for (int i = 0; i < 16; i++) {
        CHECK_NEAR(re[i], re0[i], 1e-9);
        CHECK_NEAR(im[i], im0[i], 1e-9);
    }
}

static void test_fft1d_erreurs(void)
{
    double re[6] = {0}, im[6] = {0};
    CHECK(fft1d(re, im, 6) == TDI_ERR_DIM);   /* pas une puissance de 2 */
    CHECK(fft1d(re, im, 0) == TDI_ERR_DIM);
    CHECK(fft1d(NULL, im, 4) == TDI_ERR_ARG);
    CHECK(ifft1d(re, NULL, 4) == TDI_ERR_ARG);
    CHECK(ifft1d(re, im, 3) == TDI_ERR_DIM);
}

int main(void)
{
    test_fft1d_valeurs_connues();
    test_fft1d_impulsion();
    test_ifft1d_aller_retour();
    test_fft1d_erreurs();
    return TDI_BILAN();
}
