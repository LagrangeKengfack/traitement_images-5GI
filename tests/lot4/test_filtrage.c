#include <math.h>
#include "lot4.h"
#include "tdi_test.h"

#define PI 3.14159265358979323846

static void test_masque_passe_bas(void)
{
    ImageF *m = masque_passe_bas_ideal(8, 8, 2.0);
    CHECK(m != NULL && m->largeur == 8 && m->hauteur == 8);
    CHECK_NEAR(m->data[4 * 8 + 4], 1, 0);      /* centre */
    CHECK_NEAR(m->data[4 * 8 + 6], 1, 0);      /* distance 2 : inclus */
    CHECK_NEAR(m->data[4 * 8 + 7], 0, 0);      /* distance 3 : exclu */
    CHECK_NEAR(m->data[0], 0, 0);              /* coin : hautes frequences */
    int n = 0;
    for (int i = 0; i < 64; i++) n += (int)m->data[i];
    CHECK(n == 13);                            /* disque de rayon 2 : 13 pixels */
    imagef_liberer(m);
    CHECK(masque_passe_bas_ideal(0, 8, 2) == NULL);
    CHECK(masque_passe_bas_ideal(8, 8, -1) == NULL);
}

static void test_masque_passe_haut(void)
{
    ImageF *m = masque_passe_haut_ideal(8, 8, 2.0);
    CHECK(m != NULL);
    CHECK_NEAR(m->data[4 * 8 + 4], 0, 0);      /* le centre (frequence zero) est supprime */
    CHECK_NEAR(m->data[0], 1, 0);
    int n = 0;
    for (int i = 0; i < 64; i++) n += (int)m->data[i];
    CHECK(n == 64 - 13);
    imagef_liberer(m);
}

static double alea(void)
{
    static unsigned long s = 987UL;
    s = (s * 1103515245UL + 12345UL) & 0x7fffffffUL;
    return (double)s / (double)0x7fffffffUL;
}

static void test_filtrer_masque_identite(void)
{
    ImageF *img = imagef_creer(8, 8);
    for (int i = 0; i < 64; i++) img->data[i] = (int)(alea() * 255);
    ImageF *tout = masque_passe_bas_ideal(8, 8, 100.0);   /* tout est conserve */
    ImageF *r = filtrer_frequentiel(img, tout);
    CHECK(r != NULL);
    for (int i = 0; i < 64; i++) CHECK_NEAR(r->data[i], img->data[i], 1e-8);
    imagef_liberer(r);
    imagef_liberer(tout);
    imagef_liberer(img);
}

static void test_filtrer_passe_bas_donne_la_moyenne(void)
{
    /* Passe-bas qui ne garde que la composante continue : image constante egale a la moyenne. */
    ImageF *img = imagef_creer(8, 8);
    double somme = 0;
    for (int i = 0; i < 64; i++) { img->data[i] = (int)(alea() * 255); somme += img->data[i]; }
    ImageF *m = masque_passe_bas_ideal(8, 8, 0.0);
    ImageF *r = filtrer_frequentiel(img, m);
    CHECK(r != NULL);
    for (int i = 0; i < 64; i++) CHECK_NEAR(r->data[i], somme / 64.0, 1e-8);
    imagef_liberer(r);
    imagef_liberer(m);
    imagef_liberer(img);
}

static void test_filtrer_passe_haut_supprime_le_fond(void)
{
    ImageF *img = imagef_creer(8, 8);
    for (int i = 0; i < 64; i++) img->data[i] = 100;      /* image constante : aucune haute frequence */
    ImageF *m = masque_passe_haut_ideal(8, 8, 1.0);
    ImageF *r = filtrer_frequentiel(img, m);
    CHECK(r != NULL);
    for (int i = 0; i < 64; i++) CHECK_NEAR(r->data[i], 0, 1e-8);
    imagef_liberer(r);
    imagef_liberer(m);
    imagef_liberer(img);
}

static void test_filtrer_erreurs(void)
{
    ImageF *a = imagef_creer(8, 8), *b = imagef_creer(8, 4), *c = imagef_creer(6, 6);
    CHECK(filtrer_frequentiel(a, b) == NULL);    /* tailles differentes */
    CHECK(filtrer_frequentiel(c, c) == NULL);    /* pas des puissances de 2 */
    CHECK(filtrer_frequentiel(NULL, a) == NULL);
    imagef_liberer(a); imagef_liberer(b); imagef_liberer(c);
}

static void test_rehaussement_frequentiel(void)
{
    /* Passe-haut qui retire seulement la moyenne : resultat = img + (img - moyenne) = 2 img - moyenne. */
    ImageF *img = imagef_creer(8, 8);
    double somme = 0;
    for (int i = 0; i < 64; i++) { img->data[i] = 100 + (int)(alea() * 20); somme += img->data[i]; }
    ImageF *m = masque_passe_haut_ideal(8, 8, 0.0);
    ImageF *r = rehaussement_frequentiel(img, m, 1.0);
    CHECK(r != NULL);
    for (int i = 0; i < 64; i++) CHECK_NEAR(r->data[i], 2 * img->data[i] - somme / 64.0, 1e-8);
    imagef_liberer(r);

    /* Ecretage a [0, 255]. */
    for (int i = 0; i < 64; i++) img->data[i] = (i % 2) ? 250 : 5;
    r = rehaussement_frequentiel(img, m, 5.0);
    CHECK(r != NULL);
    for (int i = 0; i < 64; i++) CHECK(r->data[i] >= 0.0 && r->data[i] <= 255.0);
    imagef_liberer(r);
    imagef_liberer(m);
    imagef_liberer(img);
}

static void test_notch_supprime_un_bruit_periodique(void)
{
    /* Image = fond 100 + bruit sinusoidal de frequence (3, 0) : le notch retrouve le fond. */
    ImageF *img = imagef_creer(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
            img->data[y * 16 + x] = 100 + 50 * cos(2 * PI * 3 * x / 16.0);
    ImageC *s = fft2d(img);
    CHECK(fftshift(s) == TDI_OK);
    int dx[1] = {3}, dy[1] = {0};
    CHECK(filtre_notch(s, dx, dy, 1, 0.5) == TDI_OK);
    CHECK(ifftshift(s) == TDI_OK);
    ImageF *r = ifft2d(s);
    CHECK(r != NULL);
    for (int i = 0; i < 256; i++) CHECK_NEAR(r->data[i], 100, 1e-8);
    imagef_liberer(r);
    imagec_liberer(s);
    imagef_liberer(img);
}

static void test_notch_erreurs(void)
{
    ImageC *s = imagec_creer(8, 8);
    int dx[1] = {1}, dy[1] = {1};
    CHECK(filtre_notch(NULL, dx, dy, 1, 1) == TDI_ERR_ARG);
    CHECK(filtre_notch(s, NULL, dy, 1, 1) == TDI_ERR_ARG);
    CHECK(filtre_notch(s, dx, dy, 1, -1) == TDI_ERR_ARG);
    CHECK(filtre_notch(s, NULL, NULL, 0, 1) == TDI_OK);   /* aucun pic : rien a faire */
    imagec_liberer(s);
}

int main(void)
{
    test_masque_passe_bas();
    test_masque_passe_haut();
    test_filtrer_masque_identite();
    test_filtrer_passe_bas_donne_la_moyenne();
    test_filtrer_passe_haut_supprime_le_fond();
    test_filtrer_erreurs();
    test_rehaussement_frequentiel();
    test_notch_supprime_un_bruit_periodique();
    test_notch_erreurs();
    return TDI_BILAN();
}
