#include <stdio.h>
#include "lot1.h"
#include "tdi_test.h"

/* Cree un petit fichier PGM temporaire pour le test, puis le relit. */
static int ecrire_fichier(const char *chemin, const char *contenu)
{
    FILE *f = fopen(chemin, "wb");
    if (!f)
        return 0;
    fputs(contenu, f);
    fclose(f);
    return 1;
}

int main(void)
{
    Image *img;
    const char *chemin_p2 = "build/test_lire_pgm_p2.pgm";
    const char *chemin_p5 = "build/test_lire_pgm_p5.pgm";
    FILE *f;

    /* P2 : 2 colonnes, 2 lignes, pixels 0 64 / 128 255 */
    CHECK(ecrire_fichier(chemin_p2,
                         "P2\n"
                         "# commentaire ignore\n"
                         "2 2\n"
                         "255\n"
                         "0 64\n"
                         "128 255\n"));
    img = lire_pgm(chemin_p2);
    CHECK(img != NULL);
    CHECK(img->largeur == 2 && img->hauteur == 2 && img->canaux == 1);
    CHECK(img->data[0] == 0);
    CHECK(img->data[1] == 64);
    CHECK(img->data[2] == 128);
    CHECK(img->data[3] == 255);
    image_liberer(img);

    /* P5 : meme image, pixels en octets bruts. */
    f = fopen(chemin_p5, "wb");
    CHECK(f != NULL);
    fprintf(f, "P5\n2 2\n255\n");
    {
        unsigned char pixels[4] = {0, 64, 128, 255};
        fwrite(pixels, 1, 4, f);
    }
    fclose(f);

    img = lire_pgm(chemin_p5);
    CHECK(img != NULL);
    CHECK(img->data[0] == 0 && img->data[1] == 64);
    CHECK(img->data[2] == 128 && img->data[3] == 255);
    image_liberer(img);

    /* Fichier absent ou argument invalide. */
    CHECK(lire_pgm("build/fichier_qui_nexiste_pas.pgm") == NULL);
    CHECK(lire_pgm(NULL) == NULL);

    remove(chemin_p2);
    remove(chemin_p5);
    return TDI_BILAN();
}
