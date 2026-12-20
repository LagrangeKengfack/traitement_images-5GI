#include "lot4.h"
#include "tdi_test.h"

/* Image binaire w x h, initialisee a 0. */
static Image *vide(int w, int h) { return image_creer(w, h, 1); }

/* Dessine un bloc de pixels objet (255) : colonnes x0..x1, lignes y0..y1. */
static void bloc(Image *img, int x0, int y0, int x1, int y1)
{
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            img->data[y * img->largeur + x] = 255;
}

static int compte(const Image *img)
{
    int n = 0;
    for (int i = 0; i < img->largeur * img->hauteur; i++)
        if (img->data[i] > 0) n++;
    return n;
}

static int px(const Image *img, int x, int y) { return img->data[y * img->largeur + x]; }

static void test_element_structurant(void)
{
    Image *c = element_structurant(ELEM_CROIX, 1);
    CHECK(c != NULL && c->largeur == 3 && c->hauteur == 3 && c->canaux == 1);
    CHECK(compte(c) == 5);                      /* croix : centre + 4 voisins */
    CHECK(px(c, 0, 0) == 0 && px(c, 1, 0) == 255 && px(c, 1, 1) == 255);
    image_liberer(c);

    Image *k = element_structurant(ELEM_CARRE, 1);
    CHECK(k != NULL && compte(k) == 9);
    image_liberer(k);

    Image *g = element_structurant(ELEM_CROIX, 2);
    CHECK(g != NULL && g->largeur == 5 && compte(g) == 13);   /* losange D4 <= 2 */
    image_liberer(g);

    Image *u = element_structurant(ELEM_CARRE, 0);
    CHECK(u != NULL && u->largeur == 1 && compte(u) == 1);
    image_liberer(u);

    CHECK(element_structurant(ELEM_CARRE, -1) == NULL);
}

static void test_erosion(void)
{
    Image *img = vide(7, 7);
    bloc(img, 2, 2, 4, 4);                      /* bloc 3x3 */
    Image *k = element_structurant(ELEM_CARRE, 1);
    Image *e = erosion(img, k, BORD_ZERO);
    CHECK(e != NULL);
    CHECK(compte(e) == 1 && px(e, 3, 3) == 255);    /* il ne reste que le centre */
    image_liberer(e);

    Image *c = element_structurant(ELEM_CROIX, 1);
    e = erosion(img, c, BORD_ZERO);
    CHECK(e != NULL && compte(e) == 1 && px(e, 3, 3) == 255);
    image_liberer(e);
    image_liberer(c);
    image_liberer(k);
    image_liberer(img);
}

static void test_erosion_bords(void)
{
    Image *img = vide(3, 3);
    bloc(img, 0, 0, 2, 2);                      /* image entierement objet */
    Image *k = element_structurant(ELEM_CARRE, 1);
    Image *e0 = erosion(img, k, BORD_ZERO);     /* hors image = fond : seul le centre survit */
    Image *er = erosion(img, k, BORD_REPLIQUE); /* bord replique : rien ne change */
    Image *em = erosion(img, k, BORD_MIROIR);
    CHECK(e0 != NULL && compte(e0) == 1);
    CHECK(er != NULL && compte(er) == 9);
    CHECK(em != NULL && compte(em) == 9);
    image_liberer(e0); image_liberer(er); image_liberer(em);

    Image *rgb = image_creer(3, 3, 3);          /* image couleur : refusee */
    CHECK(erosion(rgb, k, BORD_ZERO) == NULL);
    Image *pair = image_creer(2, 2, 1);         /* element de taille paire : refuse */
    CHECK(erosion(img, pair, BORD_ZERO) == NULL);
    CHECK(erosion(NULL, k, BORD_ZERO) == NULL);
    image_liberer(rgb); image_liberer(pair);
    image_liberer(k);
    image_liberer(img);
}

static void test_dilatation(void)
{
    Image *img = vide(7, 7);
    bloc(img, 3, 3, 3, 3);                      /* un seul pixel */
    Image *c = element_structurant(ELEM_CROIX, 1);
    Image *k = element_structurant(ELEM_CARRE, 1);
    Image *dc = dilatation(img, c, BORD_ZERO);
    Image *dk = dilatation(img, k, BORD_ZERO);
    CHECK(dc != NULL && compte(dc) == 5);       /* croix */
    CHECK(dk != NULL && compte(dk) == 9);       /* carre 3x3 */
    CHECK(px(dc, 3, 2) == 255 && px(dc, 2, 2) == 0);
    image_liberer(dc); image_liberer(dk);
    image_liberer(c); image_liberer(k);
    image_liberer(img);
}

static void test_ouverture_supprime_le_bruit(void)
{
    Image *img = vide(9, 9);
    bloc(img, 2, 2, 4, 4);                      /* objet 3x3 */
    bloc(img, 7, 0, 7, 0);                      /* pixel isole (bruit) */
    Image *k = element_structurant(ELEM_CARRE, 1);
    Image *o = ouverture(img, k, BORD_ZERO);
    CHECK(o != NULL);
    CHECK(px(o, 7, 0) == 0);                    /* le bruit a disparu */
    CHECK(compte(o) == 9 && px(o, 3, 3) == 255);/* l'objet est conserve */
    image_liberer(o);
    image_liberer(k);
    image_liberer(img);
}

static void test_fermeture_bouche_les_trous(void)
{
    Image *img = vide(7, 7);
    bloc(img, 2, 2, 4, 4);
    img->data[3 * 7 + 3] = 0;                   /* trou au centre */
    Image *k = element_structurant(ELEM_CARRE, 1);
    Image *f = fermeture(img, k, BORD_ZERO);
    CHECK(f != NULL);
    CHECK(px(f, 3, 3) == 255 && compte(f) == 9);
    image_liberer(f);
    image_liberer(k);
    image_liberer(img);
}

static void test_gradient_interne(void)
{
    Image *img = vide(7, 7);
    bloc(img, 2, 2, 4, 4);
    Image *k = element_structurant(ELEM_CARRE, 1);
    Image *g = gradient_interne(img, k, BORD_ZERO);
    CHECK(g != NULL);
    CHECK(compte(g) == 8);                      /* anneau de 8 pixels autour du centre */
    CHECK(px(g, 3, 3) == 0 && px(g, 2, 2) == 255 && px(g, 4, 3) == 255);
    image_liberer(g);
    image_liberer(k);
    image_liberer(img);
}

static void test_gradient_externe(void)
{
    Image *img = vide(7, 7);
    bloc(img, 2, 2, 4, 4);
    Image *k = element_structurant(ELEM_CARRE, 1);
    Image *g = gradient_externe(img, k, BORD_ZERO);
    CHECK(g != NULL);
    CHECK(compte(g) == 16);                     /* 5x5 - 3x3 = 16 pixels autour de l'objet */
    CHECK(px(g, 3, 3) == 0 && px(g, 1, 1) == 255 && px(g, 5, 3) == 255);
    image_liberer(g);
    image_liberer(k);
    image_liberer(img);
}

static void test_gradient_morphologique(void)
{
    Image *img = vide(7, 7);
    bloc(img, 2, 2, 4, 4);
    Image *k = element_structurant(ELEM_CARRE, 1);
    Image *m = gradient_morphologique(img, k, BORD_ZERO);
    Image *i = gradient_interne(img, k, BORD_ZERO);
    Image *e = gradient_externe(img, k, BORD_ZERO);
    CHECK(m != NULL && i != NULL && e != NULL);
    CHECK(compte(m) == 24);                     /* dilate (25) - erode (1) */
    CHECK(compte(m) == compte(i) + compte(e));  /* interne + externe = morphologique */
    for (int p = 0; p < 49; p++)
        CHECK((m->data[p] > 0) == (i->data[p] > 0 || e->data[p] > 0));
    image_liberer(m); image_liberer(i); image_liberer(e);
    image_liberer(k);
    image_liberer(img);
}

int main(void)
{
    test_element_structurant();
    test_erosion();
    test_erosion_bords();
    test_dilatation();
    test_ouverture_supprime_le_bruit();
    test_fermeture_bouche_les_trous();
    test_gradient_interne();
    test_gradient_externe();
    test_gradient_morphologique();
    return TDI_BILAN();
}
