#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(2, 2, 1);
    Image *dst;

    CHECK(src != NULL);
    src->data[0] = 0;   src->data[1] = 100;
    src->data[2] = 50;  src->data[3] = 150;

    /* Meme taille : l'image doit rester identique. */
    dst = redimensionner(src, 2, 2, INTERP_VOISIN);
    CHECK(dst != NULL);
    CHECK(dst->data[0] == 0 && dst->data[1] == 100);
    CHECK(dst->data[2] == 50 && dst->data[3] == 150);
    image_liberer(dst);

    dst = redimensionner(src, 4, 4, INTERP_BILINEAIRE);
    CHECK(dst != NULL);
    CHECK(dst->largeur == 4 && dst->hauteur == 4);
    CHECK(dst->data[0] == 0);                 /* coin haut-gauche conserve */
    CHECK(dst->data[3] == 100);               /* coin haut-droit conserve */
    image_liberer(dst);

    dst = redimensionner(src, 3, 3, INTERP_BICUBIQUE);
    CHECK(dst != NULL);
    CHECK(dst->largeur == 3 && dst->hauteur == 3);
    CHECK(dst->data[0] == 0);
    image_liberer(dst);

    CHECK(redimensionner(src, 0, 2, INTERP_VOISIN) == NULL);
    CHECK(redimensionner(src, 2, 2, (Lot1Interp)9) == NULL);
    CHECK(redimensionner(NULL, 2, 2, INTERP_VOISIN) == NULL);

    image_liberer(src);
    return TDI_BILAN();
}
