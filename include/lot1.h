/*
 * lot1.h : lecture/ecriture d'images, numerisation, profils et interpolation (lot 1).
 *
 * Conventions du lot :
 *  - les images suivent include/tdi.h (1 canal = gris, 3 canaux = RVB) ;
 *  - toute Image * renvoyee est allouee par la fonction : l'appelant la libere
 *    avec image_liberer ;
 *  - en cas d'erreur, les fonctions qui renvoient une image renvoient NULL,
 *    les autres un code TdiStatus negatif.
 */
#ifndef LOT1_H
#define LOT1_H

#include "tdi.h"

/* ---- Lecture / ecriture (formats PGM et PPM du cours) ---- */

/*
 * lire_pgm : lit une image en niveaux de gris au format PGM.
 * Accepte P2 (texte) et P5 (binaire).
 * chemin : chemin du fichier a ouvrir.
 * Retour : image 1 canal, ou NULL si le fichier est illisible ou invalide.
 */
Image *lire_pgm(const char *chemin);

#endif /* LOT1_H */
