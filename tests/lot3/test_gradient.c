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

/* Front vertical w x h : colonnes x < bord à 10, colonnes x >= bord à 50. */
static Image *front(int w, int h, int bord)
{
    Image *img = image_creer(w, h, 1);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            img->data[y * w + x] = x < bord ? 10 : 50;
    return img;
}

/* Vérifie qu'une ligne de gx vaut attendu[] et que gy est nul partout. */
static void verifier_front(const ImageF *gx, const ImageF *gy, const double *attendu)
{
    CHECK(gx != NULL && gy != NULL);
    if (!gx || !gy)
        return;
    for (int y = 0; y < gx->hauteur; y++)
        for (int x = 0; x < gx->largeur; x++) {
            CHECK_NEAR(gx->data[y * gx->largeur + x], attendu[x], 1e-9);
            CHECK_NEAR(gy->data[y * gx->largeur + x], 0.0, 1e-9);
        }
}

static void test_prewitt_sobel_isotropique(void)
{
    /* Front 10 -> 50 entre x = 2 et x = 3 : saut de 40, multiplié par la somme des poids d'une colonne. */
    Image *img = front(6, 4, 3);
    ImageF *gx = NULL, *gy = NULL;

    CHECK(prewitt(img, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    const double ap[6] = { 0, 0, 120, 120, 0, 0 };                 /* 40 . (1 + 1 + 1) */
    verifier_front(gx, gy, ap);
    imagef_liberer(gx);
    imagef_liberer(gy);

    CHECK(sobel(img, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    const double as[6] = { 0, 0, 160, 160, 0, 0 };                 /* 40 . (1 + 2 + 1) */
    verifier_front(gx, gy, as);
    imagef_liberer(gx);
    imagef_liberer(gy);

    CHECK(isotropique(img, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    double r = 40.0 * (2.0 + sqrt(2.0));                            /* 40 . (1 + racine(2) + 1) */
    const double ai[6] = { 0, 0, r, r, 0, 0 };
    verifier_front(gx, gy, ai);
    imagef_liberer(gx);
    imagef_liberer(gy);

    /* Même front tourné de 90° : la réponse passe dans Gy, positive vers le bas. */
    Image *h = image_creer(4, 6, 1);
    for (int y = 0; y < 6; y++)
        for (int x = 0; x < 4; x++)
            h->data[y * 4 + x] = y < 3 ? 10 : 50;
    CHECK(sobel(h, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    if (gx && gy) {
        CHECK_NEAR(gy->data[2 * 4 + 1], 160.0, 1e-9);
        CHECK_NEAR(gx->data[2 * 4 + 1], 0.0, 1e-9);
    }
    imagef_liberer(gx);
    imagef_liberer(gy);
    image_liberer(h);

    CHECK(sobel(NULL, BORD_ZERO, &gx, &gy) == TDI_ERR_ARG && gx == NULL && gy == NULL);
    CHECK(prewitt(img, (TdiBord)42, &gx, &gy) == TDI_ERR_ARG);
    image_liberer(img);
}

static void test_roberts(void)
{
    /* I(x, y) = 10 x : G1 = I(x, y) - I(x + 1, y + 1) = -10 et G2 = I(x + 1, y) - I(x, y + 1) = 10. */
    Image *img = image_creer(5, 5, 1);
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 5; x++)
            img->data[y * 5 + x] = (uint8_t)(10 * x);
    ImageF *g1 = NULL, *g2 = NULL;
    CHECK(roberts(img, BORD_REPLIQUE, &g1, &g2) == TDI_OK);
    if (g1 && g2) {
        CHECK_NEAR(g1->data[1 * 5 + 1], -10.0, 1e-9);
        CHECK_NEAR(g2->data[1 * 5 + 1], 10.0, 1e-9);
        CHECK_NEAR(g1->data[2 * 5 + 3], -10.0, 1e-9);
    }
    imagef_liberer(g1);
    imagef_liberer(g2);
    image_liberer(img);
}

static void test_norme_direction_seuil(void)
{
    ImageF *gx = imagef_creer(3, 1), *gy = imagef_creer(3, 1);
    gx->data[0] = 3;  gy->data[0] = -4;     /* |G| = 5, approximation 7 */
    gx->data[1] = 0;  gy->data[1] = 2;      /* direction pi/2 : intensité croissante vers le bas */
    gx->data[2] = -1; gy->data[2] = 0;      /* direction pi : croissante vers la gauche */

    ImageF *n = norme_gradient(gx, gy, 0);
    ImageF *na = norme_gradient(gx, gy, 1);
    CHECK(n && na);
    if (n && na) {
        CHECK_NEAR(n->data[0], 5.0, 1e-12);
        CHECK_NEAR(na->data[0], 7.0, 1e-12);
        CHECK_NEAR(n->data[1], 2.0, 1e-12);
    }
    ImageF *d = direction_gradient(gx, gy);
    CHECK(d != NULL);
    if (d) {
        CHECK_NEAR(d->data[0], atan2(-4.0, 3.0), 1e-12);
        CHECK_NEAR(d->data[1], 2.0 * atan(1.0), 1e-12);
        CHECK_NEAR(d->data[2], 4.0 * atan(1.0), 1e-12);
    }

    Image *b = seuiller_gradient(n, 2.5);   /* 5 > 2,5 ; 2 <= 2,5 ; 1 <= 2,5 */
    CHECK(b != NULL && b->canaux == 1);
    if (b)
        CHECK(b->data[0] == 255 && b->data[1] == 0 && b->data[2] == 0);
    image_liberer(b);

    ImageF *autre = imagef_creer(2, 1);
    CHECK(norme_gradient(gx, autre, 0) == NULL);        /* dimensions différentes */
    CHECK(direction_gradient(NULL, gy) == NULL);
    CHECK(seuiller_gradient(NULL, 1.0) == NULL);
    imagef_liberer(autre);
    imagef_liberer(n);
    imagef_liberer(na);
    imagef_liberer(d);
    imagef_liberer(gx);
    imagef_liberer(gy);
}

static void test_chaine_sobel(void)
{
    /* Exemple complet : front -> Sobel -> norme -> seuil 100 : seules les colonnes du front sont des contours. */
    Image *img = front(6, 4, 3);
    ImageF *gx = NULL, *gy = NULL;
    CHECK(sobel(img, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    ImageF *n = norme_gradient(gx, gy, 0);
    Image *c = seuiller_gradient(n, 100.0);
    CHECK(c != NULL);
    if (c) {
        const uint8_t attendu[6] = { 0, 0, 255, 255, 0, 0 };
        for (int y = 0; y < 4; y++)
            for (int x = 0; x < 6; x++)
                CHECK(c->data[y * 6 + x] == attendu[x]);
    }
    image_liberer(c);
    imagef_liberer(n);
    imagef_liberer(gx);
    imagef_liberer(gy);
    image_liberer(img);
}

static void test_contour_diagonal(void)
{
    /* Demi-plan diagonal : I = 50 si x + y >= 4, 10 sinon (7 x 7). Au pixel (2, 2), le gradient pointe vers
       le bas à droite : Gx = Gy, direction pi/4. Le masque isotrope répond plus fort que Sobel sur la diagonale
       relativement à sa réponse sur un contour vertical : c'est le but du poids racine(2). */
    Image *img = image_creer(7, 7, 1);
    for (int y = 0; y < 7; y++)
        for (int x = 0; x < 7; x++)
            img->data[y * 7 + x] = x + y >= 4 ? 50 : 10;
    ImageF *gx = NULL, *gy = NULL;
    CHECK(sobel(img, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    if (gx && gy) {
        CHECK_NEAR(gx->data[2 * 7 + 2], gy->data[2 * 7 + 2], 1e-9);
        CHECK(gx->data[2 * 7 + 2] > 0.0);
        ImageF *d = direction_gradient(gx, gy);
        CHECK(d && fabs(d->data[2 * 7 + 2] - atan(1.0)) < 1e-12);
        imagef_liberer(d);
    }
    imagef_liberer(gx);
    imagef_liberer(gy);
    image_liberer(img);
}

static void test_gradient_nul(void)
{
    /* Zone uniforme : gradient nul, norme nulle, direction atan2(0, 0) = 0, aucun contour. */
    Image *c = image_creer(4, 4, 1);
    for (int i = 0; i < 16; i++)
        c->data[i] = 128;
    ImageF *gx = NULL, *gy = NULL;
    CHECK(isotropique(c, BORD_MIROIR, &gx, &gy) == TDI_OK);
    ImageF *n = norme_gradient(gx, gy, 1);
    ImageF *d = direction_gradient(gx, gy);
    Image *b = seuiller_gradient(n, 0.0);
    CHECK(n && d && b);
    if (n && d && b)
        for (int i = 0; i < 16; i++) {
            CHECK_NEAR(n->data[i], 0.0, 1e-12);
            CHECK_NEAR(d->data[i], 0.0, 1e-12);
            CHECK(b->data[i] == 0);                     /* |G| > 0 est faux */
        }
    image_liberer(b);
    imagef_liberer(d);
    imagef_liberer(n);
    imagef_liberer(gx);
    imagef_liberer(gy);
    image_liberer(c);
}

int main(void)
{
    test_derivee_simple();
    test_contour_diagonal();
    test_gradient_nul();
    test_prewitt_sobel_isotropique();
    test_roberts();
    test_norme_direction_seuil();
    test_chaine_sobel();
    return TDI_BILAN();
}
