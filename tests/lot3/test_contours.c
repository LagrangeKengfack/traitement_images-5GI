#include "lot3.h"
#include "tdi_test.h"

/* Image binaire w x h vide ; allume() y place des pixels de contour (255). */
static Image *vide(int w, int h) { return image_creer(w, h, 1); }
static void allume(Image *img, int x, int y) { img->data[y * img->largeur + x] = 255; }
static int px(const Image *img, int x, int y) { return img->data[y * img->largeur + x]; }

static int compte(const Image *img)
{
    int n = 0;
    for (int i = 0; i < img->largeur * img->hauteur; i++)
        n += img->data[i] > 0;
    return n;
}

static void test_extremites(void)
{
    /* Segment horizontal x = 1..4 : deux extrémités, x = 1 et x = 4. */
    Image *seg = vide(6, 5);
    for (int x = 1; x <= 4; x++)
        allume(seg, x, 2);
    Image *e = extremites(seg);
    CHECK(e != NULL);
    if (e) {
        CHECK(compte(e) == 2);
        CHECK(px(e, 1, 2) == 255 && px(e, 4, 2) == 255);
    }
    image_liberer(e);
    image_liberer(seg);

    /* Contour en escalier (4-connexe) : (1,1) (2,1) (2,2) (3,2). Les bouts ont 2 voisins côte à côte. */
    Image *esc = vide(5, 4);
    allume(esc, 1, 1); allume(esc, 2, 1); allume(esc, 2, 2); allume(esc, 3, 2);
    e = extremites(esc);
    CHECK(e != NULL);
    if (e) {
        CHECK(px(e, 1, 1) == 255 && px(e, 3, 2) == 255);
        CHECK(px(e, 2, 1) == 0 && px(e, 2, 2) == 0);
        CHECK(compte(e) == 2);
    }
    image_liberer(e);
    image_liberer(esc);

    /* Pas diagonal (8-connexe) : (1,1) (2,1) (3,2) (4,2). Le pixel (2,1) a 2 voisins non adjacents : pas un bout. */
    Image *diag = vide(6, 4);
    allume(diag, 1, 1); allume(diag, 2, 1); allume(diag, 3, 2); allume(diag, 4, 2);
    e = extremites(diag);
    CHECK(e && compte(e) == 2 && px(e, 1, 1) == 255 && px(e, 4, 2) == 255);
    image_liberer(e);
    image_liberer(diag);

    /* Contour fermé (bord d'un carré) : aucune extrémité. Pixel isolé : pas une extrémité. */
    Image *ferme = vide(6, 6);
    for (int i = 1; i <= 4; i++) {
        allume(ferme, i, 1); allume(ferme, i, 4); allume(ferme, 1, i); allume(ferme, 4, i);
    }
    e = extremites(ferme);
    CHECK(e && compte(e) == 0);
    image_liberer(e);
    image_liberer(ferme);

    Image *seul = vide(3, 3);
    allume(seul, 1, 1);
    e = extremites(seul);
    CHECK(e && compte(e) == 0);
    image_liberer(e);
    image_liberer(seul);

    CHECK(extremites(NULL) == NULL);
}

/* Deux morceaux d'une même ligne y = 2 (x = 0..2 et x = 6..8) séparés par un trou de 3 pixels ; la norme
   du gradient est forte (100) tout le long de la ligne, faible (10) ailleurs. */
static void scene(Image **contours, ImageF **norme)
{
    *contours = vide(9, 5);
    *norme = imagef_creer(9, 5);
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 9; x++)
            (*norme)->data[y * 9 + x] = y == 2 ? 100.0 : 10.0;
    for (int x = 0; x <= 2; x++)
        allume(*contours, x, 2);
    for (int x = 6; x <= 8; x++)
        allume(*contours, x, 2);
}

static void test_fermer_contours(void)
{
    Image *c;
    ImageF *n;
    scene(&c, &n);

    /* longueur_max = 3 suffit : le trou est comblé par le chemin de plus forte norme, sur la ligne y = 2. */
    Image *f = fermer_contours(c, n, 3);
    CHECK(f != NULL && f->largeur == 9 && f->canaux == 1);
    if (f) {
        for (int x = 0; x < 9; x++)
            CHECK(px(f, x, 2) == 255);
        CHECK(compte(f) == 9);                      /* rien d'autre n'est ajouté : 1 pixel d'épaisseur */
    }
    image_liberer(f);

    /* longueur_max = 2 : le trou est trop grand, aucun chemin n'est gardé. */
    f = fermer_contours(c, n, 2);
    CHECK(f && compte(f) == 6 && px(f, 4, 2) == 0);
    image_liberer(f);

    /* Le chemin suit le gradient : avec une vallée de norme en diagonale, il dévie vers elle. */
    for (int x = 0; x < 9; x++)
        n->data[2 * 9 + x] = 10.0;
    n->data[1 * 9 + 3] = 90.0;     /* (3,1) */
    n->data[1 * 9 + 4] = 90.0;     /* (4,1) */
    n->data[1 * 9 + 5] = 90.0;     /* (5,1) */
    f = fermer_contours(c, n, 5);
    CHECK(f != NULL);
    if (f) {
        CHECK(px(f, 3, 1) == 255 && px(f, 4, 1) == 255 && px(f, 5, 1) == 255);
        CHECK(px(f, 4, 2) == 0);
    }
    image_liberer(f);

    /* Contour qui touche le bord droit : le bout gauche part vers la gauche sans rien rencontrer, atteint le bord
       de l'image et son chemin est effacé ; le bout droit n'a aucun voisin devant lui. Image inchangée. */
    Image *b = vide(9, 5);
    for (int x = 5; x <= 8; x++)
        allume(b, x, 2);
    Image *fb = fermer_contours(b, n, 50);
    CHECK(fb && compte(fb) == 4 && px(fb, 4, 2) == 0 && px(fb, 0, 2) == 0);
    image_liberer(fb);
    image_liberer(b);

    /* Les valeurs > 0 du contour d'entrée sont ramenées à 255. */
    Image *gris = vide(3, 1);
    gris->data[1] = 7;
    ImageF *n3 = imagef_creer(3, 1);
    Image *fg = fermer_contours(gris, n3, 1);
    CHECK(fg && fg->data[1] == 255 && fg->data[0] == 0);
    image_liberer(fg);
    imagef_liberer(n3);
    image_liberer(gris);

    /* Arguments invalides. */
    Image *rvb = image_creer(9, 5, 3);
    CHECK(extremites(rvb) == NULL);
    CHECK(fermer_contours(rvb, n, 3) == NULL);
    image_liberer(rvb);
    ImageF *autre = imagef_creer(3, 3);
    CHECK(fermer_contours(c, autre, 3) == NULL);
    CHECK(fermer_contours(c, n, 0) == NULL);
    CHECK(fermer_contours(NULL, n, 3) == NULL);
    imagef_liberer(autre);
    imagef_liberer(n);
    image_liberer(c);
}

int main(void)
{
    test_extremites();
    test_fermer_contours();
    return TDI_BILAN();
}
