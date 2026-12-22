/*
 * test_division_fusion.c : tests unitaires pour division_fusion.
 */

#include <math.h>
#include "lot5.h"
#include "tdi_test.h"

int main(void)
{
    /* ---- Image uniforme : écart-type = 0 → un seul bloc, pas de division ---- */
    Image *src = image_creer(4, 4, 1);
    Image *dst = image_creer(4, 4, 1);
    CHECK(src != NULL && dst != NULL);

    for (int i = 0; i < 16; i++) src->data[i] = 128;

    CHECK(division_fusion(src, dst, 10.0, 20.0, 1) == TDI_OK);
    /* Tous les pixels de dst doivent valoir 128 (moyenne du bloc unique). */
    for (int i = 0; i < 16; i++) CHECK(dst->data[i] == 128);

    /* ---- Image bimodale 4×2 : moitié gauche = 10, moitié droite = 200 ----
     * Avec seuil_ecart faible, les deux moitiés forment deux blocs distincts.
     * Avec seuil_fusion faible (< 190), ils ne fusionnent pas.
     * dst gauche ≈ 10, dst droite ≈ 200. */
    Image *src2 = image_creer(4, 2, 1);
    Image *dst2 = image_creer(4, 2, 1);
    CHECK(src2 != NULL && dst2 != NULL);

    /* col 0,1 = 10 ; col 2,3 = 200 */
    for (int y = 0; y < 2; y++) {
        src2->data[y * 4 + 0] = 10;
        src2->data[y * 4 + 1] = 10;
        src2->data[y * 4 + 2] = 200;
        src2->data[y * 4 + 3] = 200;
    }

    CHECK(division_fusion(src2, dst2, 5.0, 10.0, 1) == TDI_OK);
    /* Les deux régions ont des moyennes très différentes → pas de fusion. */
    CHECK(dst2->data[0] < 50);   /* région sombre */
    CHECK(dst2->data[2] > 150);  /* région claire */
    /* Les pixels d'une même région ont la même valeur dans dst. */
    CHECK(dst2->data[0] == dst2->data[1]);
    CHECK(dst2->data[2] == dst2->data[3]);

    /* ---- seuil_fusion élevé : les deux régions fusionnent ----
     * Moyenne globale ≈ (4*10 + 4*200) / 8 = 105. */
    CHECK(division_fusion(src2, dst2, 5.0, 300.0, 1) == TDI_OK);
    /* Après fusion, tous les pixels reçoivent la moyenne commune. */
    int val0 = dst2->data[0];
    for (int i = 0; i < 8; i++) CHECK(dst2->data[i] == val0);
    CHECK(val0 > 50 && val0 < 200); /* moyenne entre les deux groupes */

    /* ---- min_taille élevée : pas de subdivision possible ----
     * L'image entière forme un seul bloc → dst = moyenne globale. */
    CHECK(division_fusion(src2, dst2, 0.0, 10.0, 100) == TDI_OK);
    int v0 = dst2->data[0];
    for (int i = 0; i < 8; i++) CHECK(dst2->data[i] == v0);

    /* ---- Arguments invalides ---- */
    CHECK(division_fusion(NULL, dst,  5.0, 10.0, 1) == TDI_ERR_ARG);
    CHECK(division_fusion(src,  NULL, 5.0, 10.0, 1) == TDI_ERR_ARG);
    CHECK(division_fusion(src,  dst, -1.0, 10.0, 1) == TDI_ERR_ARG);
    CHECK(division_fusion(src,  dst,  5.0, -1.0, 1) == TDI_ERR_ARG);
    CHECK(division_fusion(src,  dst,  5.0, 10.0, 0) == TDI_ERR_ARG);

    Image *rgb = image_creer(4, 4, 3);
    CHECK(rgb != NULL);
    CHECK(division_fusion(rgb, dst, 5.0, 10.0, 1) == TDI_ERR_ARG);
    image_liberer(rgb);

    image_liberer(src);
    image_liberer(dst);
    image_liberer(src2);
    image_liberer(dst2);

    return TDI_BILAN();
}
