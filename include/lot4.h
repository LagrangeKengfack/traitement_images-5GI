/*
 * lot4.h : FFT, analyse spectrale, filtrage frequentiel et morphologie mathematique (lot 4).
 *
 * Conventions du lot :
 *  - images frequentielles : ImageC (parties reelle et imaginaire, double) ;
 *  - spectre "centre" : apres fftshift, la frequence zero est en (largeur/2, hauteur/2) ;
 *  - images binaires (morphologie) : Image a 1 canal, objet = pixel > 0, fond = 0 ;
 *    les resultats sont toujours en 0 / 255.
 */
#ifndef LOT4_H
#define LOT4_H

#include "tdi.h"

/* ---- Transformee de Fourier rapide 1D ---- */

/*
 * fft1d : FFT 1D en place (algorithme de Cooley-Tukey radix-2 iteratif), F(u) = somme f(x) e^(-2 i pi u x / n).
 * re, im : parties reelle et imaginaire (tableaux de n valeurs), remplacees par le resultat.
 * n      : taille, doit etre une puissance de 2 (voir pad_puissance_de_2).
 * Retour : TDI_OK, TDI_ERR_ARG (pointeur NULL) ou TDI_ERR_DIM (n n'est pas une puissance de 2).
 */
TdiStatus fft1d(double *re, double *im, int n);

/*
 * ifft1d : FFT 1D inverse en place (signe + dans l'exponentielle, puis division par n).
 * Memes parametres et memes codes de retour que fft1d.
 */
TdiStatus ifft1d(double *re, double *im, int n);

/* ---- Image complexe (resultat d'une FFT 2D) ---- */

/*
 * ImageC : image a valeurs complexes, 1 canal.
 * Pixel (x, y) : re[y * largeur + x] et im[y * largeur + x].
 */
typedef struct {
    int     largeur;
    int     hauteur;
    double *re;
    double *im;
} ImageC;

/* Allocation (initialisee a 0). Retourne NULL si dimensions <= 0 ou memoire insuffisante. */
ImageC *imagec_creer(int largeur, int hauteur);
void    imagec_liberer(ImageC *img);

/*
 * pad_puissance_de_2 : complete l'image avec des zeros (a droite et en bas) pour que la largeur et la
 * hauteur soient des puissances de 2, comme le demande la FFT. L'image d'origine est copiee en haut a gauche.
 * Retour : nouvelle image (a liberer avec imagef_liberer), ou NULL en cas d'erreur.
 */
ImageF *pad_puissance_de_2(const ImageF *img);

#endif /* LOT4_H */
