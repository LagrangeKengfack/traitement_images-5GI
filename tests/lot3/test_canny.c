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

int main(void)
{
    test_suppression_non_maxima();
    test_non_maxima_sur_front();
    return TDI_BILAN();
}
