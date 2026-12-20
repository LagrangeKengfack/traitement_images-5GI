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

#endif /* LOT4_H */
