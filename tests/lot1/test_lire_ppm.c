#include <stdio.h>
#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *img;
    FILE *f;
    const char *chemin_p3 = "build/test_lire_ppm_p3.ppm";
    const char *chemin_p6 = "build/test_lire_ppm_p6.ppm";

    /* P3 : 1 pixel rouge, 1 pixel vert. */
    f = fopen(chemin_p3, "wb");
    CHECK(f != NULL);
    fprintf(f, "P3\n2 1\n255\n255 0 0  0 255 0\n");
    fclose(f);

    img = lire_ppm(chemin_p3);
    CHECK(img != NULL);
    CHECK(img->largeur == 2 && img->hauteur == 1 && img->canaux == 3);
    CHECK(img->data[0] == 255 && img->data[1] == 0 && img->data[2] == 0);
    CHECK(img->data[3] == 0 && img->data[4] == 255 && img->data[5] == 0);
    image_liberer(img);

    /* P6 : un pixel bleu. */
    f = fopen(chemin_p6, "wb");
    CHECK(f != NULL);
    fprintf(f, "P6\n1 1\n255\n");
    {
        unsigned char pixel[3] = {0, 0, 255};
        fwrite(pixel, 1, 3, f);
    }
    fclose(f);

    img = lire_ppm(chemin_p6);
    CHECK(img != NULL);
    CHECK(img->data[0] == 0 && img->data[1] == 0 && img->data[2] == 255);
    image_liberer(img);

    CHECK(lire_ppm(NULL) == NULL);
    CHECK(lire_ppm("build/absent.ppm") == NULL);

    remove(chemin_p3);
    remove(chemin_p6);
    return TDI_BILAN();
}
