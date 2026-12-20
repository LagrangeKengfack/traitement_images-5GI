/*
 * tdi.h : types et conventions COMMUNS à tous les lots.
 * Fichier commun : toute modification passe par une PR dédiée, relue par le groupe.
 */
#ifndef TDI_H
#define TDI_H

#include <stddef.h>
#include <stdint.h>

/* Codes de retour : 0 = succès, négatif = erreur. */
typedef enum {
    TDI_OK       =  0,
    TDI_ERR_ARG  = -1,  /* argument invalide (pointeur NULL, paramètre hors plage) */
    TDI_ERR_MEM  = -2,  /* allocation impossible */
    TDI_ERR_IO   = -3,  /* lecture / écriture de fichier impossible */
    TDI_ERR_DIM  = -4   /* dimensions invalides ou incompatibles */
} TdiStatus;

/* Gestion des bords pour toutes les opérations de voisinage (convolution, filtres d'ordre, morphologie...). */
typedef enum {
    BORD_ZERO,     /* pixels hors image = 0 */
    BORD_MIROIR,   /* f(-x, y) = f(x, y) */
    BORD_REPLIQUE  /* on répète le pixel de bord */
} TdiBord;

/*
 * Image 8 bits : 1 canal = niveaux de gris, 3 canaux = RVB.
 * Disposition en mémoire : ligne par ligne, canaux entrelacés.
 * Pixel (x, y), canal c : data[(y * largeur + x) * canaux + c]
 * Origine (0, 0) en haut à gauche ; x = colonne, y = ligne.
 */
typedef struct {
    int      largeur;
    int      hauteur;
    int      canaux;
    uint8_t *data;
} Image;

/*
 * Image flottante à 1 canal, pour les résultats intermédiaires qui ne tiennent pas dans
 * 0..255 (gradient, laplacien, spectre...).
 * Pixel (x, y) : data[y * largeur + x]
 */
typedef struct {
    int     largeur;
    int     hauteur;
    double *data;
} ImageF;

/* Allocation (initialisée à 0). Retournent NULL en cas d'erreur (dimensions <= 0 ou mémoire). */
Image  *image_creer(int largeur, int hauteur, int canaux);
void    image_liberer(Image *img);
ImageF *imagef_creer(int largeur, int hauteur);
void    imagef_liberer(ImageF *img);

#endif /* TDI_H */
