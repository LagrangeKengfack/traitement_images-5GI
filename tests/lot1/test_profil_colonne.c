#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(3, 2, 1);
    uint8_t profil[2];

    CHECK(src != NULL);
    src->data[0] = 1; src->data[1] = 2; src->data[2] = 3;
    src->data[3] = 4; src->data[4] = 5; src->data[5] = 6;

    CHECK(profil_colonne(src, 0, profil) == TDI_OK);
    CHECK(profil[0] == 1 && profil[1] == 4);

    CHECK(profil_colonne(src, 2, profil) == TDI_OK);
    CHECK(profil[0] == 3 && profil[1] == 6);

    CHECK(profil_colonne(src, 3, profil) == TDI_ERR_DIM);
    CHECK(profil_colonne(src, -1, profil) == TDI_ERR_DIM);
    CHECK(profil_colonne(NULL, 0, profil) == TDI_ERR_ARG);
    CHECK(profil_colonne(src, 0, NULL) == TDI_ERR_ARG);

    image_liberer(src);
    return TDI_BILAN();
}
