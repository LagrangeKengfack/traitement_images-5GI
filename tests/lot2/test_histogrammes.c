/*
 * test_histogrammes.c : tests unitaires des 5 fonctions d'histogramme du lot 2
 * avec exemples d'entrées/sorties vérifiables à la main.
 */
#include "lot2.h"
#include "tdi_test.h"

static void tester_histogramme_normalise_cumule(void)
{
    /*
     * Image 2x2 en niveaux de gris :
     *   [  10  20 ]
     *   [  20  50 ]
     * Attendu : H(10)=1, H(20)=2, H(50)=1, autres=0.
     */
    Image *img = image_creer(2, 2, 1);
    CHECK(img != NULL);
    img->data[0] = 10;
    img->data[1] = 20;
    img->data[2] = 20;
    img->data[3] = 50;

    size_t hist[TDI_NIVEAUX_GRIS];
    CHECK(histogramme(img, 0, hist) == TDI_OK);
    CHECK(hist[10] == 1);
    CHECK(hist[20] == 2);
    CHECK(hist[50] == 1);
    CHECK(hist[0] == 0);
    CHECK(hist[255] == 0);

    size_t somme = 0;
    for (int k = 0; k < TDI_NIVEAUX_GRIS; k++)
        somme += hist[k];
    CHECK(somme == 4);

    /* Normalisation : h_n(10)=0.25, h_n(20)=0.50, h_n(50)=0.25. */
    double hist_n[TDI_NIVEAUX_GRIS];
    CHECK(histogramme_normalise(hist, 4, hist_n) == TDI_OK);
    CHECK_NEAR(hist_n[10], 0.25, 1e-12);
    CHECK_NEAR(hist_n[20], 0.50, 1e-12);
    CHECK_NEAR(hist_n[50], 0.25, 1e-12);
    CHECK_NEAR(hist_n[0],  0.00, 1e-12);

    /* Cumulé : C(9)=0, C(10)=0.25, C(19)=0.25, C(20)=0.75, C(50)=1.0, C(255)=1.0. */
    double hist_c[TDI_NIVEAUX_GRIS];
    CHECK(histogramme_cumule(hist_n, hist_c) == TDI_OK);
    CHECK_NEAR(hist_c[9],   0.00, 1e-12);
    CHECK_NEAR(hist_c[10],  0.25, 1e-12);
    CHECK_NEAR(hist_c[19],  0.25, 1e-12);
    CHECK_NEAR(hist_c[20],  0.75, 1e-12);
    CHECK_NEAR(hist_c[49],  0.75, 1e-12);
    CHECK_NEAR(hist_c[50],  1.00, 1e-12);
    CHECK_NEAR(hist_c[255], 1.00, 1e-12);

    /* Calcul en place (hist_c == hist_n). */
    CHECK(histogramme_cumule(hist_n, hist_n) == TDI_OK);
    CHECK_NEAR(hist_n[20],  0.75, 1e-12);
    CHECK_NEAR(hist_n[255], 1.00, 1e-12);

    /* Cas d'erreur. */
    CHECK(histogramme(NULL, 0, hist) == TDI_ERR_ARG);
    CHECK(histogramme(img, 1, hist) == TDI_ERR_ARG);
    CHECK(histogramme(img, -1, hist) == TDI_ERR_ARG);
    CHECK(histogramme(img, 0, NULL) == TDI_ERR_ARG);
    CHECK(histogramme_normalise(hist, 0, hist_n) == TDI_ERR_ARG);
    CHECK(histogramme_normalise(NULL, 4, hist_n) == TDI_ERR_ARG);
    CHECK(histogramme_cumule(NULL, hist_c) == TDI_ERR_ARG);

    image_liberer(img);
}

static void tester_histogramme_couleur(void)
{
    /* Image 2x1 RVB : pixel 0 = (10, 20, 30), pixel 1 = (10, 200, 30). */
    Image *rgb = image_creer(2, 1, 3);
    CHECK(rgb != NULL);
    rgb->data[0] = 10; rgb->data[1] = 20;  rgb->data[2] = 30;
    rgb->data[3] = 10; rgb->data[4] = 200; rgb->data[5] = 30;

    size_t hist[TDI_NIVEAUX_GRIS];
    CHECK(histogramme(rgb, 0, hist) == TDI_OK);
    CHECK(hist[10] == 2);
    CHECK(histogramme(rgb, 1, hist) == TDI_OK);
    CHECK(hist[20] == 1 && hist[200] == 1);
    CHECK(histogramme(rgb, 2, hist) == TDI_OK);
    CHECK(hist[30] == 2);
    CHECK(histogramme(rgb, 3, hist) == TDI_ERR_ARG);

    image_liberer(rgb);
}

static void tester_egalisation(void)
{
    /*
     * Image 2x2 : [10, 20 ; 20, 50]
     *   C(10)=0.25 -> round(0.25*255) = round(63.75)  = 64
     *   C(20)=0.75 -> round(0.75*255) = round(191.25) = 191
     *   C(50)=1.00 -> round(1.00*255) = 255
     * Attendu : [64, 191 ; 191, 255]
     */
    Image *img = image_creer(2, 2, 1);
    CHECK(img != NULL);
    img->data[0] = 10;
    img->data[1] = 20;
    img->data[2] = 20;
    img->data[3] = 50;

    Image *eq = egalisation(img);
    CHECK(eq != NULL);
    CHECK(eq->largeur == 2 && eq->hauteur == 2 && eq->canaux == 1);
    CHECK(eq->data[0] == 64);
    CHECK(eq->data[1] == 191);
    CHECK(eq->data[2] == 191);
    CHECK(eq->data[3] == 255);
    image_liberer(eq);

    /* Image constante : C(k) = 1.0 -> tous les pixels à 255. */
    Image *cst = image_creer(2, 2, 1);
    for (int i = 0; i < 4; i++)
        cst->data[i] = 100;
    Image *eq_cst = egalisation(cst);
    CHECK(eq_cst != NULL);
    for (int i = 0; i < 4; i++)
        CHECK(eq_cst->data[i] == 255);
    image_liberer(eq_cst);
    image_liberer(cst);

    /* Erreur sur pointeur NULL et dimensions invalides. */
    CHECK(egalisation(NULL) == NULL);
    Image invalide = { 0, 2, 1, img->data };
    CHECK(egalisation(&invalide) == NULL);

    image_liberer(img);
}

static void tester_egalisation_locale(void)
{
    /*
     * Image 3x3 :
     *   [   0   0   0 ]
     *   [   0  50 100 ]
     *   [ 100 100 100 ]
     * Pour le pixel central (1, 1) de valeur 50 avec une fenêtre 3x3 :
     *   5 pixels <= 50 sur 9 -> C_local(50) = 5/9
     *   round(5/9 * 255) = round(141.6667) = 142 (indépendant du mode de bord).
     * Pour le coin (0, 0) de valeur 0 avec fenêtre 3x3 :
     *   BORD_ZERO     : valeurs = {0,0,0, 0,0,0, 0,0,50} -> 8 pixels <= 0
     *                   -> round(8/9 * 255) = round(226.6667) = 227.
     *   BORD_REPLIQUE : valeurs = {0,0,0, 0,0,0, 0,0,50} -> 8 pixels <= 0
     *                   -> round(8/9 * 255) = round(226.6667) = 227.
     *   BORD_MIROIR   : miroir f(-1,y)=f(1,y), f(x,-1)=f(x,1) :
     *                   valeurs = {50,0,50, 0,0,0, 50,0,50} -> 5 pixels <= 0
     *                   -> round(5/9 * 255) = round(141.6667) = 142.
     */
    Image *img = image_creer(3, 3, 1);
    CHECK(img != NULL);
    const uint8_t valeurs[9] = {
          0,   0,   0,
          0,  50, 100,
        100, 100, 100
    };
    for (int i = 0; i < 9; i++)
        img->data[i] = valeurs[i];

    Image *loc_zero = egalisation_locale(img, 3, BORD_ZERO);
    Image *loc_rep  = egalisation_locale(img, 3, BORD_REPLIQUE);
    Image *loc_mir  = egalisation_locale(img, 3, BORD_MIROIR);

    CHECK(loc_zero != NULL && loc_rep != NULL && loc_mir != NULL);
    CHECK(loc_zero->data[4] == 142);
    CHECK(loc_rep->data[4]  == 142);
    CHECK(loc_mir->data[4]  == 142);
    CHECK(loc_zero->data[0] == 227);
    CHECK(loc_rep->data[0]  == 227);
    CHECK(loc_mir->data[0]  == 142);

    image_liberer(loc_zero);
    image_liberer(loc_rep);
    image_liberer(loc_mir);

    /* Fenêtre 7x7 sur une image constante 4x4 (mode miroir) -> 255 partout. */
    Image *cst = image_creer(4, 4, 1);
    for (int i = 0; i < 16; i++)
        cst->data[i] = 42;
    Image *loc_7 = egalisation_locale(cst, 7, BORD_MIROIR);
    CHECK(loc_7 != NULL);
    for (int i = 0; i < 16; i++)
        CHECK(loc_7->data[i] == 255);
    image_liberer(loc_7);
    image_liberer(cst);

    /* Cas d'erreur : pointeur NULL, fenêtre paire, fenêtre <= 0. */
    CHECK(egalisation_locale(NULL, 3, BORD_ZERO) == NULL);
    CHECK(egalisation_locale(img, 4, BORD_ZERO) == NULL);
    CHECK(egalisation_locale(img, 0, BORD_ZERO) == NULL);
    CHECK(egalisation_locale(img, -3, BORD_ZERO) == NULL);

    image_liberer(img);
}

int main(void)
{
    tester_histogramme_normalise_cumule();
    tester_histogramme_couleur();
    tester_egalisation();
    tester_egalisation_locale();
    return TDI_BILAN();
}
