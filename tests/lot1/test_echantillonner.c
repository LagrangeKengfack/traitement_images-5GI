#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(4, 4, 1);
    Image *dst;
    int x, y;

    CHECK(src != NULL);
    for (y = 0; y < 4; y++)
        for (x = 0; x < 4; x++)
            src->data[y * 4 + x] = (uint8_t)(10 * y + x);

    dst = echantillonner(src, 2);
    CHECK(dst != NULL);
    CHECK(dst->largeur == 2 && dst->hauteur == 2);
    /* On garde les pixels (0,0), (2,0), (0,2) et (2,2). */
    CHECK(dst->data[0] == 0);
    CHECK(dst->data[1] == 2);
    CHECK(dst->data[2] == 20);
    CHECK(dst->data[3] == 22);
    image_liberer(dst);

    dst = echantillonner(src, 1);
    CHECK(dst != NULL && dst->largeur == 4 && dst->data[15] == 33);
    image_liberer(dst);

    CHECK(echantillonner(src, 0) == NULL);
    CHECK(echantillonner(src, 8) == NULL); /* image trop petite */
    CHECK(echantillonner(NULL, 2) == NULL);

    image_liberer(src);
    return TDI_BILAN();
}
