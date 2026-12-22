#include <stdio.h>
#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(2, 2, 1);
    Image *lu;
    Image *couleur = image_creer(1, 1, 3);
    const char *chemin = "build/test_ecrire_pgm.pgm";

    CHECK(src != NULL);
    src->data[0] = 10;
    src->data[1] = 20;
    src->data[2] = 30;
    src->data[3] = 40;

    CHECK(ecrire_pgm(chemin, src) == TDI_OK);

    /* On relit le fichier pour verifier que les pixels n'ont pas change. */
    lu = lire_pgm(chemin);
    CHECK(lu != NULL);
    CHECK(lu->largeur == 2 && lu->hauteur == 2 && lu->canaux == 1);
    CHECK(lu->data[0] == 10 && lu->data[1] == 20);
    CHECK(lu->data[2] == 30 && lu->data[3] == 40);
    image_liberer(lu);

    /* Une image couleur ne peut pas etre sauvee en PGM. */
    CHECK(ecrire_pgm(chemin, couleur) == TDI_ERR_ARG);
    CHECK(ecrire_pgm(NULL, src) == TDI_ERR_ARG);
    CHECK(ecrire_pgm(chemin, NULL) == TDI_ERR_ARG);

    image_liberer(src);
    image_liberer(couleur);
    remove(chemin);
    return TDI_BILAN();
}
