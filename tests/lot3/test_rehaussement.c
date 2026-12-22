#include "lot3.h"
#include "tdi_test.h"

/* Image 5 x 3 dont chaque ligne vaut [10 10 50 50 50] : un front montant entre x = 1 et x = 2. */
static Image *front(void)
{
    const uint8_t ligne[5] = { 10, 10, 50, 50, 50 };
    Image *img = image_creer(5, 3, 1);
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 5; x++)
            img->data[y * 5 + x] = ligne[x];
    return img;
}

static void test_filtre_passe_haut(void)
{
    /* Zone uniforme : 0. */
    Image *c = image_creer(4, 4, 1);
    for (int i = 0; i < 16; i++)
        c->data[i] = 120;
    ImageF *hc = filtre_passe_haut(c, BORD_REPLIQUE);
    CHECK(hc != NULL);
    if (hc)
        for (int i = 0; i < 16; i++)
            CHECK_NEAR(hc->data[i], 0.0, 1e-9);
    imagef_liberer(hc);
    image_liberer(c);

    /* Impulsion 10 au centre d'un 3 x 3 nul : 8 . 10 au centre, -10 autour. */
    Image *imp = image_creer(3, 3, 1);
    imp->data[4] = 10;
    ImageF *hi = filtre_passe_haut(imp, BORD_ZERO);
    CHECK(hi != NULL);
    if (hi) {
        CHECK_NEAR(hi->data[4], 80.0, 1e-9);
        CHECK_NEAR(hi->data[0], -10.0, 1e-9);
        CHECK_NEAR(hi->data[5], -10.0, 1e-9);
    }
    imagef_liberer(hi);
    image_liberer(imp);

    CHECK(filtre_passe_haut(NULL, BORD_ZERO) == NULL);
}

static void test_accentuation_unsharp(void)
{
    /* Sur le front [10 10 50 50 50] : le côté sombre devient plus sombre, le côté clair plus clair.
       x = 1 : 10 + 8.10 - (3.10 + 2.10 + 3.50) = -110, écrêté à 0 ;
       x = 2 : 50 + 8.50 - (3.10 + 2.50 + 3.50) = 170 ; loin du front, valeurs inchangées. */
    Image *img = front();
    Image *r = accentuation_unsharp(img, BORD_REPLIQUE);
    CHECK(r != NULL && r->largeur == 5 && r->hauteur == 3);
    if (r) {
        for (int y = 0; y < 3; y++) {
            CHECK(r->data[y * 5 + 0] == 10);
            CHECK(r->data[y * 5 + 1] == 0);
            CHECK(r->data[y * 5 + 2] == 170);
            CHECK(r->data[y * 5 + 3] == 50);
            CHECK(r->data[y * 5 + 4] == 50);
        }
    }
    image_liberer(r);
    image_liberer(img);
    CHECK(accentuation_unsharp(NULL, BORD_ZERO) == NULL);
}

int main(void)
{
    test_filtre_passe_haut();
    test_accentuation_unsharp();
    return TDI_BILAN();
}
