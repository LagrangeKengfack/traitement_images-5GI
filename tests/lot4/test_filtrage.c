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

int main(void)
{
    test_masque_passe_bas();
    test_masque_passe_haut();
    return TDI_BILAN();
}
