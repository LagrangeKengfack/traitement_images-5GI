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

static void test_imagec(void)
{
    ImageC *c = imagec_creer(3, 2);
    CHECK(c != NULL);
    CHECK(c->largeur == 3 && c->hauteur == 2);
    CHECK_NEAR(c->re[5], 0, 0);
    CHECK_NEAR(c->im[5], 0, 0);
    imagec_liberer(c);
    CHECK(imagec_creer(0, 4) == NULL);
    imagec_liberer(NULL);   /* ne doit pas planter */
}

static void test_pad_puissance_de_2(void)
{
    ImageF *a = imagef_creer(5, 3);
    for (int i = 0; i < 15; i++) a->data[i] = i + 1;
    ImageF *p = pad_puissance_de_2(a);
    CHECK(p != NULL);
    CHECK(p->largeur == 8 && p->hauteur == 4);
    CHECK_NEAR(p->data[0 * 8 + 0], 1, 0);     /* l'original est en haut a gauche */
    CHECK_NEAR(p->data[2 * 8 + 4], 15, 0);
    CHECK_NEAR(p->data[0 * 8 + 5], 0, 0);     /* le reste est a zero */
    CHECK_NEAR(p->data[3 * 8 + 0], 0, 0);
    imagef_liberer(p);
    imagef_liberer(a);

    ImageF *b = imagef_creer(16, 4);          /* deja en puissances de 2 : meme taille */
    ImageF *q = pad_puissance_de_2(b);
    CHECK(q != NULL && q->largeur == 16 && q->hauteur == 4);
    imagef_liberer(q);
    imagef_liberer(b);
    CHECK(pad_puissance_de_2(NULL) == NULL);
}

static void test_fft2d_image_constante(void)
{
    /* Image constante : tout est dans la composante continue F(0,0) = somme des pixels. */
    ImageF *img = imagef_creer(8, 4);
    for (int i = 0; i < 32; i++) img->data[i] = 5;
    ImageC *s = fft2d(img);
    CHECK(s != NULL);
    CHECK_NEAR(s->re[0], 160, 1e-9);
    for (int i = 1; i < 32; i++) {
        CHECK_NEAR(s->re[i], 0, 1e-9);
        CHECK_NEAR(s->im[i], 0, 1e-9);
    }
    imagec_liberer(s);
    imagef_liberer(img);
}

static void test_fft2d_sinus_pic_de_frequence(void)
{
    /* cos(2 pi 3 x / 16) : deux pics en u = 3 et u = 13 (= -3), de hauteur 16*16/2 = 128. */
    ImageF *img = imagef_creer(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
            img->data[y * 16 + x] = cos(2 * PI * 3 * x / 16.0);
    ImageC *s = fft2d(img);
    CHECK(s != NULL);
    CHECK_NEAR(s->re[0 * 16 + 3], 128, 1e-8);
    CHECK_NEAR(s->re[0 * 16 + 13], 128, 1e-8);
    CHECK_NEAR(s->re[0], 0, 1e-8);
    CHECK_NEAR(s->re[5 * 16 + 3], 0, 1e-8);
    imagec_liberer(s);
    imagef_liberer(img);
}

static void test_ifft2d_aller_retour(void)
{
    ImageF *img = imagef_creer(16, 8);
    for (int i = 0; i < 128; i++) img->data[i] = (int)(alea() * 255);
    ImageC *s = fft2d(img);
    ImageF *r = ifft2d(s);
    CHECK(r != NULL && r->largeur == 16 && r->hauteur == 8);
    for (int i = 0; i < 128; i++)
        CHECK_NEAR(r->data[i], img->data[i], 1e-8);
    imagef_liberer(r);
    imagec_liberer(s);
    imagef_liberer(img);
}

static void test_fft2d_erreurs(void)
{
    ImageF *img = imagef_creer(6, 4);          /* 6 n'est pas une puissance de 2 */
    CHECK(fft2d(img) == NULL);
    imagef_liberer(img);
    CHECK(fft2d(NULL) == NULL);
    CHECK(ifft2d(NULL) == NULL);
}

static void test_fftshift_place_le_zero_au_centre(void)
{
    ImageC *s = imagec_creer(8, 4);
    s->re[0] = 7;                      /* composante continue en (0, 0) */
    s->im[0] = -1;
    CHECK(fftshift(s) == TDI_OK);
    CHECK_NEAR(s->re[2 * 8 + 4], 7, 0);   /* maintenant en (largeur/2, hauteur/2) = (4, 2) */
    CHECK_NEAR(s->im[2 * 8 + 4], -1, 0);
    CHECK_NEAR(s->re[0], 0, 0);
    imagec_liberer(s);
}

static void test_ifftshift_inverse_de_fftshift(void)
{
    /* Verifie aussi les dimensions impaires (5 x 3). */
    int dims[2][2] = {{8, 4}, {5, 3}};
    for (int d = 0; d < 2; d++) {
        int w = dims[d][0], h = dims[d][1];
        ImageC *s = imagec_creer(w, h);
        ImageC *o = imagec_creer(w, h);
        for (int i = 0; i < w * h; i++) { s->re[i] = o->re[i] = i; s->im[i] = o->im[i] = -i; }
        CHECK(fftshift(s) == TDI_OK);
        CHECK_NEAR(s->re[(h / 2) * w + w / 2], 0, 0);   /* l'origine est au centre */
        CHECK(ifftshift(s) == TDI_OK);
        for (int i = 0; i < w * h; i++) {
            CHECK_NEAR(s->re[i], o->re[i], 0);
            CHECK_NEAR(s->im[i], o->im[i], 0);
        }
        imagec_liberer(s);
        imagec_liberer(o);
    }
    CHECK(fftshift(NULL) == TDI_ERR_ARG);
    CHECK(ifftshift(NULL) == TDI_ERR_ARG);
}

int main(void)
{
    test_fft1d_valeurs_connues();
    test_fft1d_impulsion();
    test_ifft1d_aller_retour();
    test_fft1d_erreurs();
    test_imagec();
    test_pad_puissance_de_2();
    test_fft2d_image_constante();
    test_fft2d_sinus_pic_de_frequence();
    test_ifft2d_aller_retour();
    test_fft2d_erreurs();
    test_fftshift_place_le_zero_au_centre();
    test_ifftshift_inverse_de_fftshift();
    return TDI_BILAN();
}
