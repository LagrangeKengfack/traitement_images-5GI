#include "lot3.h"
#include "tdi_test.h"

static ImageF *remplie(int w, int h, const double *v)
{
    ImageF *f = imagef_creer(w, h);
    for (int i = 0; i < w * h; i++)
        f->data[i] = v[i];
    return f;
}

static ImageF *constante(int w, int h, double v)
{
    ImageF *f = imagef_creer(w, h);
    for (int i = 0; i < w * h; i++)
        f->data[i] = v;
    return f;
}

static void test_suppression_non_maxima(void)
{
    double pi = 4.0 * atan(1.0);

    /* Profil horizontal [1 3 5 3 1], gradient horizontal : seul le sommet reste. */
    const double v[5] = { 1, 3, 5, 3, 1 };
    ImageF *n = remplie(5, 1, v);
    ImageF *d0 = constante(5, 1, 0.0);
    ImageF *s = suppression_non_maxima(n, d0);
    CHECK(s != NULL);
    if (s) {
        CHECK_NEAR(s->data[2], 5.0, 1e-12);
        CHECK(s->data[0] == 0.0 && s->data[1] == 0.0 && s->data[3] == 0.0 && s->data[4] == 0.0);
    }
    imagef_liberer(s);

    /* Direction pi : même axe que 0, même résultat. */
    ImageF *dpi = constante(5, 1, pi);
    s = suppression_non_maxima(n, dpi);
    CHECK(s && s->data[2] == 5.0 && s->data[1] == 0.0);
    imagef_liberer(s);
    imagef_liberer(dpi);
    imagef_liberer(d0);
    imagef_liberer(n);

    /* Même profil en colonne, gradient vertical (pi/2 ou -pi/2). */
    ImageF *nc = remplie(1, 5, v);
    ImageF *dv = constante(1, 5, -pi / 2.0);
    s = suppression_non_maxima(nc, dv);
    CHECK(s && s->data[2] == 5.0 && s->data[1] == 0.0 && s->data[3] == 0.0);
    imagef_liberer(s);
    imagef_liberer(dv);
    imagef_liberer(nc);

    /* 3 x 3 : centre 5, diagonale principale 3, autres voisins 9.
       Gradient à 45° : on compare à la diagonale, le centre est gardé.
       Gradient horizontal : on compare aux voisins gauche et droit (9), le centre est supprimé. */
    const double c[9] = { 3, 9, 9,
                          9, 5, 9,
                          9, 9, 3 };
    ImageF *n3 = remplie(3, 3, c);
    ImageF *d45 = constante(3, 3, pi / 4.0);
    s = suppression_non_maxima(n3, d45);
    CHECK(s && s->data[4] == 5.0);
    imagef_liberer(s);
    ImageF *dh = constante(3, 3, 0.0);
    s = suppression_non_maxima(n3, dh);
    CHECK(s && s->data[4] == 0.0);
    imagef_liberer(s);
    imagef_liberer(dh);
    imagef_liberer(d45);
    d45 = NULL;

    /* Gradient à 135° (vers le bas à gauche) : on compare à l'anti-diagonale. */
    const double c2[9] = { 9, 9, 3,
                           9, 5, 9,
                           3, 9, 9 };
    ImageF *n4 = remplie(3, 3, c2);
    ImageF *d135 = constante(3, 3, 3.0 * pi / 4.0);
    s = suppression_non_maxima(n4, d135);
    CHECK(s && s->data[4] == 5.0);
    imagef_liberer(s);
    s = suppression_non_maxima(n4, d45 = constante(3, 3, pi / 4.0));   /* diagonale principale : 9 > 5 */
    CHECK(s && s->data[4] == 0.0);
    imagef_liberer(s);
    imagef_liberer(d45);
    imagef_liberer(d135);
    imagef_liberer(n4);

    ImageF *autre = imagef_creer(2, 2);
    CHECK(suppression_non_maxima(n3, autre) == NULL);
    CHECK(suppression_non_maxima(NULL, n3) == NULL);
    imagef_liberer(autre);
    imagef_liberer(n3);
}

static void test_non_maxima_sur_front(void)
{
    /* Front 10 -> 50 : Sobel répond sur 2 colonnes égales (x = 3 et 4) ; après suppression, une seule reste. */
    Image *img = image_creer(8, 5, 1);
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 8; x++)
            img->data[y * 8 + x] = x < 4 ? 10 : 50;
    ImageF *gx = NULL, *gy = NULL;
    CHECK(sobel(img, BORD_REPLIQUE, &gx, &gy) == TDI_OK);
    ImageF *n = norme_gradient(gx, gy, 0);
    ImageF *d = direction_gradient(gx, gy);
    ImageF *s = suppression_non_maxima(n, d);
    CHECK(s != NULL);
    if (s)
        for (int y = 0; y < 5; y++)
            for (int x = 0; x < 8; x++)
                CHECK_NEAR(s->data[y * 8 + x], x == 3 ? 160.0 : 0.0, 1e-9);
    imagef_liberer(s);
    imagef_liberer(d);
    imagef_liberer(n);
    imagef_liberer(gx);
    imagef_liberer(gy);
    image_liberer(img);
}

static void test_seuillage_hysteresis(void)
{
    /* [0 5 12 5 3 5 0], seuils 4 et 10 : 12 est sûr ; ses voisins à 5 (> 4) s'y ajoutent ; 3 arrête la
       propagation ; le 5 de droite, faible et non relié à un pixel fort, est éliminé. */
    const double v[7] = { 0, 5, 12, 5, 3, 5, 0 };
    ImageF *n = remplie(7, 1, v);
    Image *b = seuillage_hysteresis(n, 4.0, 10.0);
    CHECK(b != NULL && b->canaux == 1);
    if (b) {
        const uint8_t attendu[7] = { 0, 255, 255, 255, 0, 0, 0 };
        for (int i = 0; i < 7; i++)
            CHECK(b->data[i] == attendu[i]);
    }
    image_liberer(b);

    /* Seuils égaux : simple seuillage. */
    b = seuillage_hysteresis(n, 10.0, 10.0);
    CHECK(b && b->data[2] == 255 && b->data[1] == 0);
    image_liberer(b);
    CHECK(seuillage_hysteresis(n, 10.0, 4.0) == NULL);             /* bas > haut */
    CHECK(seuillage_hysteresis(n, NAN, 4.0) == NULL);              /* seuil non défini */
    CHECK(seuillage_hysteresis(NULL, 1.0, 2.0) == NULL);
    imagef_liberer(n);

    /* Propagation en 8-connexité, y compris en diagonale, sur une chaîne de pixels faibles. */
    const double c[16] = { 20, 0, 0, 0,
                            0, 5, 0, 0,
                            0, 0, 5, 0,
                            0, 0, 0, 5 };
    ImageF *nd = remplie(4, 4, c);
    b = seuillage_hysteresis(nd, 4.0, 10.0);
    CHECK(b && b->data[0] == 255 && b->data[5] == 255 && b->data[10] == 255 && b->data[15] == 255);
    CHECK(b && b->data[1] == 0);
    image_liberer(b);
    imagef_liberer(nd);
}

/* Carré clair (200) de côtés x, y dans [5, 10] sur fond sombre (20), image 16 x 16. */
static Image *carre(void)
{
    Image *img = image_creer(16, 16, 1);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
            img->data[y * 16 + x] = (x >= 5 && x <= 10 && y >= 5 && y <= 10) ? 200 : 20;
    return img;
}

static void test_canny(void)
{
    Image *img = carre();
    Image *c = canny(img, 1.0, 50.0, 150.0);
    CHECK(c != NULL && c->largeur == 16 && c->hauteur == 16 && c->canaux == 1);
    if (c) {
        int total = 0, loin = 0, haut = 0, bas = 0, gauche = 0, droite = 0;
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++) {
                if (!c->data[y * 16 + x])
                    continue;
                CHECK(c->data[y * 16 + x] == 255);
                total++;
                /* Tout contour est à 1 pixel au plus du bord du carré (entre x = 4,5 et 10,11...). */
                int pres_x = (x >= 4 && x <= 5) || (x >= 10 && x <= 11);
                int pres_y = (y >= 4 && y <= 5) || (y >= 10 && y <= 11);
                int dans = x >= 4 && x <= 11 && y >= 4 && y <= 11;
                if (!dans || !(pres_x || pres_y))
                    loin++;
                if (y <= 5 && x >= 6 && x <= 9) haut++;
                if (y >= 10 && x >= 6 && x <= 9) bas++;
                if (x <= 5 && y >= 6 && y <= 9) gauche++;
                if (x >= 10 && y >= 6 && y <= 9) droite++;
            }
        CHECK(loin == 0);
        CHECK(haut > 0 && bas > 0 && gauche > 0 && droite > 0);   /* les 4 côtés sont détectés */
        CHECK(total <= 32);                                        /* contours fins : ~ périmètre (24) */
        CHECK(c->data[8 * 16 + 8] == 0 && c->data[0] == 0);        /* ni l'intérieur, ni le fond */
    }
    image_liberer(c);

    /* Image uniforme : aucun contour. */
    Image *u = image_creer(10, 10, 1);
    for (int i = 0; i < 100; i++)
        u->data[i] = 90;
    Image *cu = canny(u, 1.4, 10.0, 30.0);
    CHECK(cu != NULL);
    if (cu)
        for (int i = 0; i < 100; i++)
            CHECK(cu->data[i] == 0);
    image_liberer(cu);
    image_liberer(u);

    CHECK(canny(img, 0.0, 10.0, 20.0) == NULL);
    CHECK(canny(img, 1.0, 30.0, 20.0) == NULL);
    CHECK(canny(NULL, 1.0, 10.0, 20.0) == NULL);
    image_liberer(img);
}

int main(void)
{
    test_suppression_non_maxima();
    test_non_maxima_sur_front();
    test_seuillage_hysteresis();
    test_canny();
    return TDI_BILAN();
}
