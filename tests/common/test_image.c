#include "tdi.h"
#include "tdi_test.h"

int main(void)
{
    Image *g = image_creer(4, 3, 1);
    CHECK(g != NULL);
    CHECK(g->largeur == 4 && g->hauteur == 3 && g->canaux == 1);
    CHECK(g->data[(2 * 4 + 3) * 1] == 0); /* initialisée à 0 */
    image_liberer(g);

    CHECK(image_creer(0, 3, 1) == NULL);  /* dimension invalide */
    CHECK(image_creer(4, 3, 2) == NULL);  /* 2 canaux non géré */

    ImageF *f = imagef_creer(2, 2);
    CHECK(f != NULL);
    CHECK_NEAR(f->data[3], 0.0, 0.0);
    imagef_liberer(f);

    return TDI_BILAN();
}
