/*
 * test_voisinage.c : tests unitaires pour voisins_4 et voisins_8.
 */

#include "lot5.h"
#include "tdi_test.h"

/* Vérifie qu'une paire (x,y) est présente dans le tableau retourné. */
static int contient(const int xs[], const int ys[], int nb, int x, int y)
{
    for (int i = 0; i < nb; i++)
        if (xs[i] == x && ys[i] == y)
            return 1;
    return 0;
}

int main(void)
{
    int xs[8], ys[8], nb;

    /* ---- voisins_4 : pixel central d'une image 3×3 ---- */
    voisins_4(1, 1, 3, 3, xs, ys, &nb);
    CHECK(nb == 4);
    CHECK(contient(xs, ys, nb, 2, 1)); /* E */
    CHECK(contient(xs, ys, nb, 0, 1)); /* O */
    CHECK(contient(xs, ys, nb, 1, 2)); /* S */
    CHECK(contient(xs, ys, nb, 1, 0)); /* N */

    /* ---- voisins_4 : coin supérieur gauche (0,0) → 2 voisins seulement ---- */
    voisins_4(0, 0, 3, 3, xs, ys, &nb);
    CHECK(nb == 2);
    CHECK(contient(xs, ys, nb, 1, 0)); /* E */
    CHECK(contient(xs, ys, nb, 0, 1)); /* S */

    /* ---- voisins_4 : coin inférieur droit (2,2) → 2 voisins ---- */
    voisins_4(2, 2, 3, 3, xs, ys, &nb);
    CHECK(nb == 2);
    CHECK(contient(xs, ys, nb, 1, 2)); /* O */
    CHECK(contient(xs, ys, nb, 2, 1)); /* N */

    /* ---- voisins_4 : bord gauche (0,1) → 3 voisins ---- */
    voisins_4(0, 1, 3, 3, xs, ys, &nb);
    CHECK(nb == 3);

    /* ---- voisins_4 : image 1×1 → aucun voisin ---- */
    voisins_4(0, 0, 1, 1, xs, ys, &nb);
    CHECK(nb == 0);

    /* ---- voisins_8 : pixel central d'une image 3×3 → 8 voisins ---- */
    voisins_8(1, 1, 3, 3, xs, ys, &nb);
    CHECK(nb == 8);
    CHECK(contient(xs, ys, nb, 2, 1)); /* E  */
    CHECK(contient(xs, ys, nb, 2, 0)); /* NE */
    CHECK(contient(xs, ys, nb, 1, 0)); /* N  */
    CHECK(contient(xs, ys, nb, 0, 0)); /* NO */
    CHECK(contient(xs, ys, nb, 0, 1)); /* O  */
    CHECK(contient(xs, ys, nb, 0, 2)); /* SO */
    CHECK(contient(xs, ys, nb, 1, 2)); /* S  */
    CHECK(contient(xs, ys, nb, 2, 2)); /* SE */

    /* ---- voisins_8 : coin (0,0) d'une image 3×3 → 3 voisins ---- */
    voisins_8(0, 0, 3, 3, xs, ys, &nb);
    CHECK(nb == 3);
    CHECK(contient(xs, ys, nb, 1, 0)); /* E  */
    CHECK(contient(xs, ys, nb, 0, 1)); /* S  */
    CHECK(contient(xs, ys, nb, 1, 1)); /* SE */

    /* ---- voisins_8 : bord haut (1,0) → 5 voisins ---- */
    voisins_8(1, 0, 3, 3, xs, ys, &nb);
    CHECK(nb == 5);

    /* ---- voisins_8 : image 1×1 → aucun voisin ---- */
    voisins_8(0, 0, 1, 1, xs, ys, &nb);
    CHECK(nb == 0);

    return TDI_BILAN();
}
