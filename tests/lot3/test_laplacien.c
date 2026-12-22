#include "lot3.h"
#include "tdi_test.h"

/* Front 4 x 3 : chaque ligne vaut [10 10 50 50]. */
static Image *front(void)
{
    const uint8_t ligne[4] = { 10, 10, 50, 50 };
    Image *img = image_creer(4, 3, 1);
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 4; x++)
            img->data[y * 4 + x] = ligne[x];
    return img;
}

static ImageF *ligne_f(int n, const double *v)
{
    ImageF *f = imagef_creer(n, 1);
    for (int i = 0; i < n; i++)
        f->data[i] = v[i];
    return f;
}

static void test_laplacien(void)
{
    Image *img = front();

    /* 4 voisins : x = 1 -> 10 + 50 + 10 + 10 - 4.10 = 40 ; x = 2 -> 10 + 50 + 50 + 50 - 4.50 = -40. */
    ImageF *l4 = laplacien(img, 4, BORD_REPLIQUE);
    CHECK(l4 != NULL);
    if (l4) {
        const double a4[4] = { 0, 40, -40, 0 };
        for (int y = 0; y < 3; y++)
            for (int x = 0; x < 4; x++)
                CHECK_NEAR(l4->data[y * 4 + x], a4[x], 1e-9);
    }

    /* 8 voisins : x = 1 -> 3.10 + 2.10 + 3.50 - 8.10 = 120. */
    ImageF *l8 = laplacien(img, 8, BORD_REPLIQUE);
    CHECK(l8 != NULL);
    if (l8) {
        CHECK_NEAR(l8->data[1 * 4 + 1], 120.0, 1e-9);
        CHECK_NEAR(l8->data[1 * 4 + 2], -120.0, 1e-9);
        CHECK_NEAR(l8->data[1 * 4 + 0], 0.0, 1e-9);
    }

    CHECK(laplacien(img, 6, BORD_REPLIQUE) == NULL);
    CHECK(laplacien(NULL, 4, BORD_REPLIQUE) == NULL);
    imagef_liberer(l8);
    imagef_liberer(l4);
    image_liberer(img);
}

static void test_passages_par_zero(void)
{
    /* Sur le front, le laplacien vaut [0 40 -40 0] : un seul passage, entre x = 1 et x = 2.
       Égalité des valeurs absolues : on marque le premier pixel, x = 1. Contour de 1 pixel. */
    Image *img = front();
    ImageF *l4 = laplacien(img, 4, BORD_REPLIQUE);
    Image *z = passages_par_zero(l4, 0.0);
    CHECK(z != NULL && z->largeur == 4 && z->hauteur == 3);
    if (z) {
        const uint8_t attendu[4] = { 0, 255, 0, 0 };
        for (int y = 0; y < 3; y++)
            for (int x = 0; x < 4; x++)
                CHECK(z->data[y * 4 + x] == attendu[x]);
    }
    image_liberer(z);

    /* Le saut vaut 80 : un seuil de 100 l'ignore. */
    Image *zs = passages_par_zero(l4, 100.0);
    CHECK(zs != NULL);
    if (zs)
        for (int i = 0; i < 12; i++)
            CHECK(zs->data[i] == 0);
    image_liberer(zs);
    imagef_liberer(l4);
    image_liberer(img);

    /* Pixel nul entre +5 et -5 : c'est lui le passage. */
    const double v1[3] = { 5, 0, -5 };
    ImageF *f1 = ligne_f(3, v1);
    Image *z1 = passages_par_zero(f1, 0.0);
    CHECK(z1 && z1->data[0] == 0 && z1->data[1] == 255 && z1->data[2] == 0);
    image_liberer(z1);
    imagef_liberer(f1);

    /* [10 -2] : on marque le pixel le plus proche de 0. */
    const double v2[2] = { 10, -2 };
    ImageF *f2 = ligne_f(2, v2);
    Image *z2 = passages_par_zero(f2, 0.0);
    CHECK(z2 && z2->data[0] == 0 && z2->data[1] == 255);
    image_liberer(z2);
    imagef_liberer(f2);

    CHECK(passages_par_zero(NULL, 0.0) == NULL);
}

int main(void)
{
    test_laplacien();
    test_passages_par_zero();
    return TDI_BILAN();
}
