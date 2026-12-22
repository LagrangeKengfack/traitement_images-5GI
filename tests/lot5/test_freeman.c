/*
 * test_freeman.c : tests unitaires pour freeman.
 */

#include <stdlib.h>
#include "lot5.h"
#include "tdi_test.h"

/* Vérifie que tous les codes sont dans [0..7] */
static int codes_valides(const int *code, int n)
{
    for (int i = 0; i < n; i++)
        if (code[i] < 0 || code[i] > 7) return 0;
    return 1;
}

int main(void)
{
    int *code = NULL;
    int  longueur = 0;

    /* ---- Image vide → contour vide ---- */
    Image *src = image_creer(4, 4, 1);
    CHECK(src != NULL);
    CHECK(freeman(src, &code, &longueur) == TDI_OK);
    CHECK(longueur == 0);
    CHECK(code == NULL);

    /* ---- Pixel unique → contour vide (objet isolé, aucun voisin objet) ---- */
    src->data[1 * 4 + 1] = 255; /* pixel (1,1) */
    CHECK(freeman(src, &code, &longueur) == TDI_OK);
    CHECK(longueur == 0);
    free(code); code = NULL;

    /* ---- Carré plein 3×3 centré sur une image 5×5 ----
     * Le contour d'un carré 3×3 en 8-connexité a 8 pas.
     *   . . . . .
     *   . X X X .
     *   . X X X .
     *   . X X X .
     *   . . . . .
     */
    image_liberer(src);
    src = image_creer(5, 5, 1);
    CHECK(src != NULL);
    for (int y = 1; y <= 3; y++)
        for (int x = 1; x <= 3; x++)
            src->data[y * 5 + x] = 255;

    CHECK(freeman(src, &code, &longueur) == TDI_OK);
    CHECK(longueur > 0);
    CHECK(codes_valides(code, longueur));
    /* Un carré 3×3 a un périmètre de 8 pixels de bord → 8 codes */
    CHECK(longueur == 8);
    free(code); code = NULL;

    /* ---- Ligne horizontale de 4 pixels ----
     *   X X X X
     * Contour aller-retour : 6 codes (3 E + 3 O ou équivalent) */
    image_liberer(src);
    src = image_creer(4, 1, 1);
    CHECK(src != NULL);
    for (int x = 0; x < 4; x++) src->data[x] = 255;

    CHECK(freeman(src, &code, &longueur) == TDI_OK);
    CHECK(longueur > 0);
    CHECK(codes_valides(code, longueur));
    free(code); code = NULL;

    /* ---- Arguments invalides ---- */
    CHECK(freeman(NULL, &code, &longueur) == TDI_ERR_ARG);
    CHECK(freeman(src,  NULL,  &longueur) == TDI_ERR_ARG);
    CHECK(freeman(src,  &code, NULL)      == TDI_ERR_ARG);

    Image *rgb = image_creer(4, 1, 3);
    CHECK(rgb != NULL);
    CHECK(freeman(rgb, &code, &longueur) == TDI_ERR_ARG);
    image_liberer(rgb);

    image_liberer(src);
    return TDI_BILAN();
}
