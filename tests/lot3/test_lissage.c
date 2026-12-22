#include "lot3.h"
#include "tdi_test.h"

static void test_noyau_moyenneur(void)
{
    ImageF *k = noyau_moyenneur(3);
    CHECK(k != NULL && k->largeur == 3 && k->hauteur == 3);
    if (k)
        for (int i = 0; i < 9; i++)
            CHECK_NEAR(k->data[i], 1.0 / 9.0, 1e-12);
    imagef_liberer(k);

    ImageF *k11 = noyau_moyenneur(11);
    CHECK(k11 && k11->largeur == 11);
    imagef_liberer(k11);

    CHECK(noyau_moyenneur(4) == NULL);      /* taille paire : pas de centre */
    CHECK(noyau_moyenneur(0) == NULL);
}

static void test_filtre_moyenneur(void)
{
    /* Impulsion 90 au centre d'une image 5 x 5 nulle : le 3 x 3 étale 90 / 9 = 10 sur le voisinage. */
    Image *img = image_creer(5, 5, 1);
    img->data[2 * 5 + 2] = 90;
    Image *r = filtre_moyenneur(img, 3, BORD_ZERO);
    CHECK(r != NULL && r->largeur == 5 && r->canaux == 1);
    if (r) {
        CHECK(r->data[2 * 5 + 2] == 10);
        CHECK(r->data[1 * 5 + 1] == 10 && r->data[3 * 5 + 3] == 10);
        CHECK(r->data[0] == 0 && r->data[2 * 5 + 0] == 0);
    }
    image_liberer(r);
    CHECK(filtre_moyenneur(img, 2, BORD_ZERO) == NULL);
    CHECK(filtre_moyenneur(NULL, 3, BORD_ZERO) == NULL);
    image_liberer(img);
}

static void test_noyau_gaussien(void)
{
    ImageF *k = noyau_gaussien(5, 1.4);
    CHECK(k != NULL && k->largeur == 5 && k->hauteur == 5);
    if (k) {
        double s = 0.0;
        for (int i = 0; i < 25; i++)
            s += k->data[i];
        CHECK_NEAR(s, 1.0, 1e-12);                              /* normalisé */
        CHECK_NEAR(k->data[0], k->data[24], 1e-12);             /* symétrique */
        CHECK_NEAR(k->data[1 * 5 + 2], k->data[2 * 5 + 1], 1e-12);
        CHECK(k->data[12] > k->data[13] && k->data[13] > k->data[14]); /* décroît depuis le centre */
        /* Proche du 5 x 5 entier du cours (centre 10/98, coin 1/98), à une unité près sur 98. */
        CHECK_NEAR(k->data[12] * 98.0, 10.0, 1.0);
        CHECK_NEAR(k->data[0] * 98.0, 1.0, 1.0);
    }
    imagef_liberer(k);

    /* Valeur exacte pour 3 x 3, sigma = 1 : centre = 1 / (1 + 4 e^-0,5 + 4 e^-1). */
    ImageF *k3 = noyau_gaussien(3, 1.0);
    CHECK(k3 && fabs(k3->data[4] - 1.0 / (1.0 + 4.0 * exp(-0.5) + 4.0 * exp(-1.0))) < 1e-12);
    imagef_liberer(k3);

    CHECK(noyau_gaussien(4, 1.0) == NULL);
    CHECK(noyau_gaussien(3, 0.0) == NULL);
    CHECK(noyau_gaussien(3, -1.0) == NULL);
}

static void test_filtre_gaussien(void)
{
    /* Image constante : inchangée (bords répliqués). */
    Image *c = image_creer(6, 6, 1);
    for (int i = 0; i < 36; i++)
        c->data[i] = 77;
    Image *rc = filtre_gaussien(c, 5, 1.4, BORD_REPLIQUE);
    CHECK(rc != NULL);
    if (rc)
        for (int i = 0; i < 36; i++)
            CHECK(rc->data[i] == 77);
    image_liberer(rc);
    image_liberer(c);

    /* Impulsion : étalement symétrique, maximum au centre. */
    Image *img = image_creer(7, 7, 1);
    img->data[3 * 7 + 3] = 200;
    Image *r = filtre_gaussien(img, 3, 1.0, BORD_ZERO);
    CHECK(r != NULL);
    if (r) {
        CHECK(r->data[3 * 7 + 3] > r->data[3 * 7 + 4]);
        CHECK(r->data[3 * 7 + 4] == r->data[3 * 7 + 2] && r->data[2 * 7 + 3] == r->data[4 * 7 + 3]);
        CHECK(r->data[0] == 0);
    }
    image_liberer(r);
    CHECK(filtre_gaussien(img, 3, 0.0, BORD_ZERO) == NULL);
    image_liberer(img);
}

int main(void)
{
    test_noyau_moyenneur();
    test_filtre_moyenneur();
    test_noyau_gaussien();
    test_filtre_gaussien();
    return TDI_BILAN();
}
