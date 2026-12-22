#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    /* Image 512 x 512 en 8 bits : 512 * 512 * 8 = 2 097 152 bits. */
    CHECK(taille_stockage_bits(512, 512, 8) == 2097152L);
    CHECK(taille_stockage_bits(2, 3, 8) == 48L);
    CHECK(taille_stockage_bits(1, 1, 1) == 1L);

    CHECK(taille_stockage_bits(0, 10, 8) == -1);
    CHECK(taille_stockage_bits(10, -1, 8) == -1);
    CHECK(taille_stockage_bits(10, 10, 0) == -1);

    return TDI_BILAN();
}
