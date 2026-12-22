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

/*
 * ecrire_pgm : enregistre une image 1 canal au format PGM binaire (P5).
 * chemin : fichier a creer (ecrase s'il existe deja).
 * img    : image en niveaux de gris.
 * Retour : TDI_OK, TDI_ERR_ARG ou TDI_ERR_IO.
 */
TdiStatus ecrire_pgm(const char *chemin, const Image *img);

/*
 * lire_ppm : lit une image couleur au format PPM.
 * Accepte P3 (texte) et P6 (binaire).
 * chemin : chemin du fichier a ouvrir.
 * Retour : image 3 canaux (R, G, B entrelaces), ou NULL en cas d'erreur.
 */
Image *lire_ppm(const char *chemin);

/*
 * ecrire_ppm : enregistre une image 3 canaux au format PPM binaire (P6).
 * chemin : fichier a creer.
 * img    : image RVB.
 * Retour : TDI_OK, TDI_ERR_ARG, TDI_ERR_DIM ou TDI_ERR_IO.
 */
TdiStatus ecrire_ppm(const char *chemin, const Image *img);

/*
 * lire_image : lit une image d'apres l'extension du fichier.
 * ".pgm" / ".PGM" -> lire_pgm ; ".ppm" / ".PPM" -> lire_ppm.
 * Les autres extensions (PNG, JPEG, ...) ne sont pas gerees dans ce lot.
 * Retour : image lue, ou NULL si l'extension est inconnue ou si la lecture echoue.
 */
Image *lire_image(const char *chemin);

/*
 * ecrire_image : enregistre l'image d'apres l'extension du fichier.
 * ".pgm" -> ecrire_pgm (image 1 canal) ; ".ppm" -> ecrire_ppm (image 3 canaux).
 * Retour : TDI_OK, ou un code d'erreur (argument, extension inconnue, E/S).
 */
TdiStatus ecrire_image(const char *chemin, const Image *img);

/* ---- Numerisation ---- */

/*
 * rgb_vers_gris : convertit une image RVB en niveaux de gris.
 * Formule du cours (luminance) : Y = 0,299 R + 0,587 G + 0,114 B.
 * src : image 3 canaux.
 * Retour : image 1 canal, ou NULL si src n'est pas une image couleur valide.
 */
Image *rgb_vers_gris(const Image *src);

/*
 * extraire_canal : recopie un seul canal d'une image RVB dans une image grise.
 * src   : image 3 canaux.
 * canal : 'R', 'G' ou 'B' (minuscules acceptees).
 * Retour : image 1 canal, ou NULL si les arguments sont invalides.
 */
Image *extraire_canal(const Image *src, char canal);

/*
 * echantillonner : reduit la resolution spatiale en gardant 1 pixel sur "facteur".
 * Exemple : facteur = 2 sur une image 4x4 donne une image 2x2.
 * src     : image 1 ou 3 canaux.
 * facteur : pas d'echantillonnage (>= 1).
 * Retour : image plus petite, ou NULL si les arguments sont invalides.
 */
Image *echantillonner(const Image *src, int facteur);

/*
 * quantifier : reduit la resolution tonale a L = 2^k_bits niveaux.
 * Exemple : k_bits = 1 ne garde que 2 niveaux (noir et blanc).
 * src    : image 1 ou 3 canaux.
 * k_bits : nombre de bits par canal, entre 1 et 8.
 * Retour : image quantifiee, ou NULL si les arguments sont invalides.
 */
Image *quantifier(const Image *src, int k_bits);

/*
 * taille_stockage_bits : applique la formule du cours b = M x N x K.
 * m : nombre de lignes ; n : nombre de colonnes ; k : bits par pixel.
 * Retour : nombre de bits necessaires, ou -1 si un argument est invalide.
 */
long taille_stockage_bits(int m, int n, int k);

/* ---- Profils d'intensite ---- */

/*
 * profil_ligne : recopie les intensites de la ligne y dans le tableau profil.
 * src    : image 1 canal.
 * y      : indice de ligne, entre 0 et hauteur-1.
 * profil : tableau d'au moins "largeur" cases, fourni par l'appelant.
 * Retour : TDI_OK, TDI_ERR_ARG ou TDI_ERR_DIM.
 */
TdiStatus profil_ligne(const Image *src, int y, uint8_t *profil);

/*
 * profil_colonne : recopie les intensites de la colonne x dans le tableau profil.
 * src    : image 1 canal.
 * x      : indice de colonne, entre 0 et largeur-1.
 * profil : tableau d'au moins "hauteur" cases, fourni par l'appelant.
 * Retour : TDI_OK, TDI_ERR_ARG ou TDI_ERR_DIM.
 */
TdiStatus profil_colonne(const Image *src, int x, uint8_t *profil);

/*
 * profil_segment : releve les intensites le long du segment (x0,y0) -> (x1,y1).
 * On parcourt les pixels avec l'algorithme de Bresenham (ligne discrete).
 * src       : image 1 canal.
 * profil    : tableau fourni par l'appelant, au moins largeur+hauteur cases.
 * nb_points : recoit le nombre de pixels ecrits dans profil.
 * Retour    : TDI_OK, TDI_ERR_ARG ou TDI_ERR_DIM (point hors image).
 */
TdiStatus profil_segment(const Image *src, int x0, int y0, int x1, int y1,
                         uint8_t *profil, int *nb_points);

/* ---- Interpolation et redimensionnement ---- */

/*
 * zoom_plus_proche_voisin : agrandit l'image en recopiant chaque pixel.
 * Cours : "copie de chaque colonne et de chaque rang".
 * src     : image 1 ou 3 canaux.
 * facteur : facteur d'agrandissement entier (>= 1).
 * Retour  : image de taille (largeur*facteur) x (hauteur*facteur), ou NULL.
 */
Image *zoom_plus_proche_voisin(const Image *src, int facteur);

/*
 * zoom_bilineaire : agrandit l'image en interpolant les 4 pixels voisins.
 * src     : image 1 ou 3 canaux.
 * facteur : facteur d'agrandissement entier (>= 1).
 * Retour  : image agrandie, ou NULL si les arguments sont invalides.
 */
Image *zoom_bilineaire(const Image *src, int facteur);

/*
 * zoom_bicubique : agrandit l'image avec 16 pixels voisins (4x4).
 * Pour un zoom x2, le milieu suit la formule du cours :
 *   y = (-x_prev + 9 x_i + 9 x_suivant - x_suivant2) / 16.
 * src     : image 1 ou 3 canaux.
 * facteur : facteur d'agrandissement entier (>= 1).
 * Retour  : image agrandie, ou NULL si les arguments sont invalides.
 */
Image *zoom_bicubique(const Image *src, int facteur);

/* Methodes possibles pour redimensionner. */
typedef enum {
    INTERP_VOISIN = 0,     /* plus proche voisin */
    INTERP_BILINEAIRE = 1, /* 4 voisins */
    INTERP_BICUBIQUE = 2   /* 16 voisins */
} Lot1Interp;

/*
 * redimensionner : produit une image de taille quelconque.
 * src              : image 1 ou 3 canaux.
 * nouvelle_largeur : largeur voulue (> 0).
 * nouvelle_hauteur : hauteur voulue (> 0).
 * methode          : INTERP_VOISIN, INTERP_BILINEAIRE ou INTERP_BICUBIQUE.
 * Retour           : nouvelle image, ou NULL si les arguments sont invalides.
 */
Image *redimensionner(const Image *src, int nouvelle_largeur, int nouvelle_hauteur,
                      Lot1Interp methode);

#endif /* LOT1_H */
