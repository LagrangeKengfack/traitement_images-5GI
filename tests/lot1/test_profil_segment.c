#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(3, 3, 1);
    uint8_t profil[8];
    int n = 0;
    int i;

    CHECK(src != NULL);
    for (i = 0; i < 9; i++)
        src->data[i] = (uint8_t)(i + 1);
    /* Image :
     * 1 2 3
     * 4 5 6
     * 7 8 9
     */

    /* Segment horizontal : premiere ligne. */
    CHECK(profil_segment(src, 0, 0, 2, 0, profil, &n) == TDI_OK);
    CHECK(n == 3);
    CHECK(profil[0] == 1 && profil[1] == 2 && profil[2] == 3);

    /* Diagonale principale. */
    CHECK(profil_segment(src, 0, 0, 2, 2, profil, &n) == TDI_OK);
    CHECK(n == 3);
    CHECK(profil[0] == 1 && profil[1] == 5 && profil[2] == 9);

    /* Un seul point. */
    CHECK(profil_segment(src, 1, 1, 1, 1, profil, &n) == TDI_OK);
    CHECK(n == 1 && profil[0] == 5);

    CHECK(profil_segment(src, 0, 0, 3, 0, profil, &n) == TDI_ERR_DIM);
    CHECK(profil_segment(NULL, 0, 0, 1, 1, profil, &n) == TDI_ERR_ARG);
    CHECK(profil_segment(src, 0, 0, 1, 1, NULL, &n) == TDI_ERR_ARG);

    image_liberer(src);
    return TDI_BILAN();
}
