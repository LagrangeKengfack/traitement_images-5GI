#include "lot3.h"
#include "tdi_test.h"

/* Image 1 canal w x h remplie avec les valeurs v (ligne par ligne). */
static Image *image_de(int w, int h, const uint8_t *v)
{
    Image *img = image_creer(w, h, 1);
    if (img)
        for (int i = 0; i < w * h; i++)
            img->data[i] = v[i];
    return img;
}

static ImageF *noyau_de(int w, int h, const double *v)
{
    ImageF *k = imagef_creer(w, h);
    if (k)
        for (int i = 0; i < w * h; i++)
            k->data[i] = v[i];
    return k;
}

/* Compare n pixels consécutifs à partir de px avec les valeurs attendues. */
static int ligne_egale(const uint8_t *px, const uint8_t *attendu, int n)
{
    for (int i = 0; i < n; i++)
        if (px[i] != attendu[i])
            return 0;
    return 1;
}

static void test_pad(void)
{
    /* Ligne [1 2 3], marge 2 : exemple d'entrée / sortie pour chaque règle de bord. */
    const uint8_t v[3] = { 1, 2, 3 };
    Image *src = image_de(3, 1, v);

    Image *z = pad(src, 2, BORD_ZERO);
    CHECK(z != NULL && z->largeur == 7 && z->hauteur == 5);
    const uint8_t az[7] = { 0, 0, 1, 2, 3, 0, 0 };
    CHECK(z && ligne_egale(z->data + 2 * 7, az, 7));     /* ligne du milieu */
    CHECK(z && z->data[0] == 0);                         /* coin : hors image */
    image_liberer(z);

    Image *r = pad(src, 2, BORD_REPLIQUE);
    const uint8_t ar[7] = { 1, 1, 1, 2, 3, 3, 3 };
    CHECK(r && ligne_egale(r->data, ar, 7));             /* en haut : ligne répliquée */
    image_liberer(r);

    Image *m = pad(src, 2, BORD_MIROIR);
    const uint8_t am[7] = { 3, 2, 1, 2, 3, 2, 1 };       /* f(-x) = f(x), bord non répété */
    CHECK(m && ligne_egale(m->data + 2 * 7, am, 7));
    image_liberer(m);
    image_liberer(src);

    /* Miroir avec une marge plus grande que l'image : réflexion périodique. */
    const uint8_t v2[2] = { 1, 2 };
    Image *petit = image_de(2, 1, v2);
    Image *mp = pad(petit, 3, BORD_MIROIR);
    const uint8_t amp[8] = { 2, 1, 2, 1, 2, 1, 2, 1 };
    CHECK(mp && ligne_egale(mp->data + 3 * 8, amp, 8));
    image_liberer(mp);

    /* Image 3 canaux : chaque canal est recopié. */
    Image *rvb = image_creer(1, 1, 3);
    rvb->data[0] = 10; rvb->data[1] = 20; rvb->data[2] = 30;
    Image *pr = pad(rvb, 1, BORD_REPLIQUE);
    CHECK(pr && pr->canaux == 3 && pr->data[0] == 10 && pr->data[1] == 20 && pr->data[2] == 30);
    image_liberer(pr);
    image_liberer(rvb);

    CHECK(pad(NULL, 1, BORD_ZERO) == NULL);
    CHECK(pad(petit, -1, BORD_ZERO) == NULL);
    image_liberer(petit);
}

static void test_convolution2d(void)
{
    /* Une impulsion convoluée par un noyau reproduit le noyau (ici [1 2 3], divisé par sa somme 6 puis
       multiplié par l'impulsion 6). Cela vérifie le sens de la formule I(i - u, j - v). */
    const uint8_t v[5] = { 0, 0, 6, 0, 0 };
    const double k123[3] = { 1, 2, 3 };
    Image *imp = image_de(5, 1, v);
    ImageF *k = noyau_de(3, 1, k123);
    ImageF *r = convolution2d(imp, k, BORD_ZERO);
    CHECK(r != NULL && r->largeur == 5 && r->hauteur == 1);
    if (r) {
        CHECK_NEAR(r->data[0], 0.0, 1e-9);
        CHECK_NEAR(r->data[1], 1.0, 1e-9);
        CHECK_NEAR(r->data[2], 2.0, 1e-9);
        CHECK_NEAR(r->data[3], 3.0, 1e-9);
        CHECK_NEAR(r->data[4], 0.0, 1e-9);
    }
    imagef_liberer(r);
    imagef_liberer(k);
    image_liberer(imp);

    /* Noyau 3 x 3 de 1 sur une image constante 10 : division par la somme 9. */
    Image *c = image_creer(4, 4, 1);
    for (int i = 0; i < 16; i++)
        c->data[i] = 10;
    const double uns[9] = { 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    ImageF *k9 = noyau_de(3, 3, uns);
    ImageF *rr = convolution2d(c, k9, BORD_REPLIQUE);
    CHECK(rr && rr->data[0] == 10.0 && rr->data[5] == 10.0);            /* bords répliqués : constant */
    ImageF *rz = convolution2d(c, k9, BORD_ZERO);
    CHECK(rz != NULL);
    if (rz) {
        CHECK_NEAR(rz->data[0], 40.0 / 9.0, 1e-9);                     /* coin : 4 pixels sur 9 */
        CHECK_NEAR(rz->data[1], 60.0 / 9.0, 1e-9);                     /* bord : 6 pixels sur 9 */
        CHECK_NEAR(rz->data[5], 10.0, 1e-9);                           /* intérieur */
    }
    imagef_liberer(rr);
    imagef_liberer(rz);

    /* Noyau de somme nulle : pas de division. */
    const double d[3] = { -1, 0, 1 };
    ImageF *kd = noyau_de(3, 1, d);
    ImageF *rd = convolution2d(c, kd, BORD_REPLIQUE);
    CHECK(rd && rd->data[5] == 0.0);
    imagef_liberer(rd);

    CHECK(convolution2d(NULL, k9, BORD_ZERO) == NULL);
    CHECK(convolution2d(c, NULL, BORD_ZERO) == NULL);
    Image *rvb = image_creer(2, 2, 3);
    CHECK(convolution2d(rvb, k9, BORD_ZERO) == NULL);                   /* 3 canaux refusés */
    image_liberer(rvb);
    imagef_liberer(kd);
    imagef_liberer(k9);
    image_liberer(c);
}

static void test_convolution_partielle(void)
{
    /* Image constante 10 : avec le noyau restreint et renormalisé, les bords restent à 10
       (alors que convolution2d en BORD_ZERO donne 40/9 dans le coin). */
    Image *c = image_creer(4, 4, 1);
    for (int i = 0; i < 16; i++)
        c->data[i] = 10;
    const double uns[9] = { 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    ImageF *k9 = noyau_de(3, 3, uns);
    ImageF *r = convolution_partielle(c, k9);
    CHECK(r != NULL);
    if (r)
        for (int i = 0; i < 16; i++)
            CHECK_NEAR(r->data[i], 10.0, 1e-9);
    imagef_liberer(r);

    /* Noyau de somme nulle [-1 0 1] : pas de renormalisation, la partie hors image est ignorée. */
    const uint8_t v[3] = { 10, 20, 40 };
    Image *l = image_de(3, 1, v);
    const double d[3] = { 1, 0, -1 };       /* convolution : I(x + 1) - I(x - 1) */
    ImageF *kd = noyau_de(3, 1, d);
    ImageF *rd = convolution_partielle(l, kd);
    CHECK(rd != NULL);
    if (rd) {
        CHECK_NEAR(rd->data[0], 20.0, 1e-9);     /* I(1) seul, I(-1) ignoré */
        CHECK_NEAR(rd->data[1], 30.0, 1e-9);     /* 40 - 10 */
        CHECK_NEAR(rd->data[2], -20.0, 1e-9);    /* -I(1) seul */
    }
    imagef_liberer(rd);
    imagef_liberer(kd);
    image_liberer(l);

    CHECK(convolution_partielle(c, NULL) == NULL);
    imagef_liberer(k9);
    image_liberer(c);
}

static void test_convolution2d_bords(void)
{
    /* Ligne [10 20 40], noyau moyenneur 1 x 3 (somme 3) : seul le traitement du bord change les extrémités.
       Miroir  : x = 0 voit [20 10 20] -> 50/3 ; x = 2 voit [20 40 20] -> 80/3.
       Réplique : x = 0 voit [10 10 20] -> 40/3 ; x = 2 voit [20 40 40] -> 100/3. */
    Image *l = image_creer(3, 1, 1);
    l->data[0] = 10; l->data[1] = 20; l->data[2] = 40;
    ImageF *k = imagef_creer(3, 1);
    for (int i = 0; i < 3; i++)
        k->data[i] = 1.0;

    ImageF *m = convolution2d(l, k, BORD_MIROIR);
    CHECK(m != NULL);
    if (m) {
        CHECK_NEAR(m->data[0], 50.0 / 3.0, 1e-9);
        CHECK_NEAR(m->data[1], 70.0 / 3.0, 1e-9);
        CHECK_NEAR(m->data[2], 80.0 / 3.0, 1e-9);
    }
    ImageF *r = convolution2d(l, k, BORD_REPLIQUE);
    CHECK(r != NULL);
    if (r) {
        CHECK_NEAR(r->data[0], 40.0 / 3.0, 1e-9);
        CHECK_NEAR(r->data[2], 100.0 / 3.0, 1e-9);
    }
    imagef_liberer(m);
    imagef_liberer(r);
    imagef_liberer(k);
    image_liberer(l);

    /* Noyau vertical 1 x 3 [1 2 3] sur une impulsion en colonne : même propriété qu'en horizontal. */
    Image *col = image_creer(1, 5, 1);
    col->data[2] = 6;
    ImageF *kv = imagef_creer(1, 3);
    kv->data[0] = 1; kv->data[1] = 2; kv->data[2] = 3;
    ImageF *rv = convolution2d(col, kv, BORD_ZERO);
    CHECK(rv != NULL);
    if (rv) {
        CHECK_NEAR(rv->data[1], 1.0, 1e-9);
        CHECK_NEAR(rv->data[2], 2.0, 1e-9);
        CHECK_NEAR(rv->data[3], 3.0, 1e-9);
    }
    imagef_liberer(rv);

    /* Le noyau est plus grand que l'image : la marge du pad suffit toujours. */
    ImageF *grand = imagef_creer(7, 7);
    for (int i = 0; i < 49; i++)
        grand->data[i] = 1.0;
    ImageF *rg = convolution2d(col, grand, BORD_MIROIR);
    CHECK(rg != NULL && rg->largeur == 1 && rg->hauteur == 5);
    imagef_liberer(rg);
    imagef_liberer(grand);

    /* Arguments invalides. */
    ImageF vide = { 0, 3, kv->data };
    CHECK(convolution2d(col, &vide, BORD_ZERO) == NULL);
    CHECK(convolution_partielle(col, &vide) == NULL);
    CHECK(convolution2d(col, kv, (TdiBord)42) == NULL);
    CHECK(pad(col, 1, (TdiBord)42) == NULL);
    imagef_liberer(kv);
    image_liberer(col);
}

static void test_partielle_egale_interieur(void)
{
    /* Loin des bords, convolution_partielle et convolution2d donnent le même résultat. */
    Image *img = image_creer(6, 6, 1);
    for (int i = 0; i < 36; i++)
        img->data[i] = (uint8_t)((i * 37) % 251);
    ImageF *k = imagef_creer(3, 3);
    for (int i = 0; i < 9; i++)
        k->data[i] = (double)(i + 1);
    ImageF *a = convolution2d(img, k, BORD_ZERO);
    ImageF *b = convolution_partielle(img, k);
    CHECK(a != NULL && b != NULL);
    if (a && b)
        for (int y = 1; y < 5; y++)
            for (int x = 1; x < 5; x++)
                CHECK_NEAR(a->data[y * 6 + x], b->data[y * 6 + x], 1e-9);
    imagef_liberer(a);
    imagef_liberer(b);
    imagef_liberer(k);
    image_liberer(img);
}

int main(void)
{
    test_pad();
    test_convolution2d();
    test_convolution2d_bords();
    test_partielle_egale_interieur();
    test_convolution_partielle();
    return TDI_BILAN();
}
