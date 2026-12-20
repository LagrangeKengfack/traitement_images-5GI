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

int main(void)
{
    test_module();
    test_phase();
    return TDI_BILAN();
}
