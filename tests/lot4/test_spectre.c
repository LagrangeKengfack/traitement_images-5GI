#include <math.h>
#include "lot4.h"
#include "tdi_test.h"

#define PI 3.14159265358979323846

static void test_module(void)
{
    ImageC *s = imagec_creer(2, 1);
    s->re[0] = 3;  s->im[0] = 4;       /* |3+4i| = 5 */
    s->re[1] = -2; s->im[1] = 0;       /* |-2| = 2 */
    ImageF *m = module(s);
    CHECK(m != NULL && m->largeur == 2 && m->hauteur == 1);
    CHECK_NEAR(m->data[0], 5, 1e-12);
    CHECK_NEAR(m->data[1], 2, 1e-12);
    imagef_liberer(m);
    imagec_liberer(s);
    CHECK(module(NULL) == NULL);
}

static void test_phase(void)
{
    ImageC *s = imagec_creer(4, 1);
    s->re[0] = 1;  s->im[0] = 0;       /* 0 */
    s->re[1] = 0;  s->im[1] = 1;       /* pi/2 */
    s->re[2] = -1; s->im[2] = 0;       /* pi */
    s->re[3] = 0;  s->im[3] = -1;      /* -pi/2 */
    ImageF *p = phase(s);
    CHECK(p != NULL);
    CHECK_NEAR(p->data[0], 0, 1e-12);
    CHECK_NEAR(p->data[1], PI / 2, 1e-12);
    CHECK_NEAR(p->data[2], PI, 1e-12);
    CHECK_NEAR(p->data[3], -PI / 2, 1e-12);
    imagef_liberer(p);
    imagec_liberer(s);
    CHECK(phase(NULL) == NULL);
}

static void test_spectre_log(void)
{
    ImageC *s = imagec_creer(2, 1);
    s->re[0] = 3; s->im[0] = 4;        /* |F| = 5  ->  log(6) */
    s->re[1] = 0; s->im[1] = 0;        /* |F| = 0  ->  log(1) = 0 */
    ImageF *l = spectre_log(s);
    CHECK(l != NULL);
    CHECK_NEAR(l->data[0], log(6.0), 1e-12);
    CHECK_NEAR(l->data[1], 0, 1e-12);
    imagef_liberer(l);
    imagec_liberer(s);
    CHECK(spectre_log(NULL) == NULL);
}

static void test_energie_par_rayon_composante_continue(void)
{
    /* Toute l'energie est a la frequence zero (centre) : 100 % des le rayon 0. */
    ImageC *s = imagec_creer(8, 8);
    s->re[4 * 8 + 4] = 10;
    double p[6];
    CHECK(energie_par_rayon(s, p, 6) == TDI_OK);
    for (int r = 0; r < 6; r++) CHECK_NEAR(p[r], 1.0, 1e-12);
    imagec_liberer(s);
}

static void test_energie_par_rayon_spectre_uniforme(void)
{
    /* Spectre uniforme : la fraction est le nombre de pixels du disque / 64 ; croissante, et 1 au rayon max. */
    ImageC *s = imagec_creer(8, 8);
    for (int i = 0; i < 64; i++) s->re[i] = 1;
    double p[8];
    CHECK(energie_par_rayon(s, p, 8) == TDI_OK);
    CHECK_NEAR(p[0], 1.0 / 64.0, 1e-12);       /* seul le centre */
    CHECK_NEAR(p[1], 5.0 / 64.0, 1e-12);       /* centre + 4 voisins */
    for (int r = 1; r < 8; r++) CHECK(p[r] >= p[r - 1]);
    CHECK_NEAR(p[7], 1.0, 1e-12);
    imagec_liberer(s);

    double q[1];
    CHECK(energie_par_rayon(NULL, q, 1) == TDI_ERR_ARG);
    ImageC *v = imagec_creer(4, 4);
    CHECK(energie_par_rayon(v, q, 0) == TDI_ERR_ARG);
    CHECK(energie_par_rayon(v, q, 1) == TDI_OK);   /* energie nulle */
    CHECK_NEAR(q[0], 0, 0);
    imagec_liberer(v);
}

int main(void)
{
    test_module();
    test_phase();
    test_spectre_log();
    test_energie_par_rayon_composante_continue();
    test_energie_par_rayon_spectre_uniforme();
    return TDI_BILAN();
}
