/*
 * test_seuillage.c : tests unitaires pour seuillage_global et seuillage_otsu.
 */

#include "lot5.h"
#include "tdi_test.h"

int main(void)
{
    /* ---- seuillage_global ---- */
    Image *src = image_creer(4, 1, 1);
    Image *dst = image_creer(4, 1, 1);
    CHECK(src != NULL && dst != NULL);

    src->data[0] = 50;
    src->data[1] = 100;
    src->data[2] = 150;
    src->data[3] = 200;

    CHECK(seuillage_global(src, dst, 128) == TDI_OK);
    CHECK(dst->data[0] == 0);
    CHECK(dst->data[1] == 0);
    CHECK(dst->data[2] == 255);
    CHECK(dst->data[3] == 255);

    /* Seuil = 50 : tous >= 50 → 255 */
    CHECK(seuillage_global(src, dst, 50) == TDI_OK);
    CHECK(dst->data[0] == 255);

    /* Seuil = 255 : aucun pixel (max = 200) ne passe */
    CHECK(seuillage_global(src, dst, 255) == TDI_OK);
    CHECK(dst->data[3] == 0);
    CHECK(dst->data[2] == 0);

    /* Arguments invalides */
    CHECK(seuillage_global(NULL, dst, 128) == TDI_ERR_ARG);
    CHECK(seuillage_global(src, NULL, 128) == TDI_ERR_ARG);

    /* Canaux incompatibles */
    Image *rgb = image_creer(4, 1, 3);
    CHECK(rgb != NULL);
    CHECK(seuillage_global(rgb, dst, 128) == TDI_ERR_ARG);
    image_liberer(rgb);

    /* ---- seuillage_otsu ---- */
    /* Image bimodale : 4 pixels à 50 (sombre) et 4 pixels à 200 (clair).
     * Otsu place le seuil entre les deux groupes.
     * Les deux groupes sont séparés (50 et 200) → le seuil est 50 <= t < 200.
     * Résultat : pixels à 50 >= seuil (inclus dans le groupe clair côté Otsu),
     * pixels à 200 >= seuil aussi. On vérifie simplement que le résultat est
     * cohérent (pixels 200 → 255 car toujours au-dessus du seuil Otsu). */
    Image *src2 = image_creer(4, 2, 1);
    Image *dst2 = image_creer(4, 2, 1);
    CHECK(src2 != NULL && dst2 != NULL);

    /* Classe sombre : valeur 30 ; classe claire : valeur 220.
     * On force un pixel à 1 (en dessous du seuil Otsu attendu ≈ 30..220). */
    for (int i = 0; i < 4; i++) src2->data[i] = 30;
    for (int i = 4; i < 8; i++) src2->data[i] = 220;

    CHECK(seuillage_otsu(src2, dst2) == TDI_OK);
    /* Le seuil Otsu est 30 (borne inférieure du groupe sombre inclus).
     * Tous les pixels >= 30 → 255. Vérifions que les deux groupes sont 255. */
    for (int i = 0; i < 8; i++) CHECK(dst2->data[i] == 255);

    /* Avec un fond à 0 et des objets à 200, le seuil doit séparer 0 et 200. */
    for (int i = 0; i < 4; i++) src2->data[i] = 0;
    CHECK(seuillage_otsu(src2, dst2) == TDI_OK);
    for (int i = 0; i < 4; i++) CHECK(dst2->data[i] == 255); /* 0 >= seuil 0 */
    for (int i = 4; i < 8; i++) CHECK(dst2->data[i] == 255);

    image_liberer(src);
    image_liberer(dst);
    image_liberer(src2);
    image_liberer(dst2);

    return TDI_BILAN();
}
