#include <math.h>
#include <stdlib.h>
#include "lot4.h"

/* valeur_dedans : valeur du masque a distance <= d0 du centre ; valeur_dehors : ailleurs. */
static ImageF *masque_disque(int largeur, int hauteur, double d0, double valeur_dedans, double valeur_dehors)
{
    if (largeur <= 0 || hauteur <= 0 || d0 < 0.0)
        return NULL;
    ImageF *m = imagef_creer(largeur, hauteur);
    if (!m)
        return NULL;
    int cx = largeur / 2, cy = hauteur / 2;
    for (int y = 0; y < hauteur; y++)
        for (int x = 0; x < largeur; x++)
            m->data[(size_t)y * largeur + x] =
                hypot((double)(x - cx), (double)(y - cy)) <= d0 ? valeur_dedans : valeur_dehors;
    return m;
}

ImageF *masque_passe_bas_ideal(int largeur, int hauteur, double d0)
{
    return masque_disque(largeur, hauteur, d0, 1.0, 0.0);
}

ImageF *masque_passe_haut_ideal(int largeur, int hauteur, double d0)
{
    return masque_disque(largeur, hauteur, d0, 0.0, 1.0);
}
