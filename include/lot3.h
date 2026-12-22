/*
 * lot3.h : convolution, lissage, rehaussement, contours (gradient, laplacien) et Canny (lot 3).
 *
 * Conventions du lot :
 *  - les filtres travaillent sur des images en niveaux de gris (Image à 1 canal) ; une image à
 *    3 canaux est refusée (retour NULL ou TDI_ERR_ARG). Seul pad accepte aussi 3 canaux ;
 *  - un noyau (ou masque) de convolution est une ImageF : coefficient (i, j) dans data[j * largeur + i],
 *    origine du noyau en ((largeur - 1) / 2, (hauteur - 1) / 2), soit le centre pour une taille impaire ;
 *  - les résultats signés ou non bornés (gradient, laplacien, passe-haut) sont des ImageF ;
 *    les images lissées ou rehaussées sont des Image, arrondies et écrêtées à [0, 255] ;
 *  - les images binaires de contours valent 0 (fond) ou 255 (contour) ;
 *  - toute image ou tout noyau retourné est à libérer par l'appelant (image_liberer / imagef_liberer).
 */
#ifndef LOT3_H
#define LOT3_H

#include "tdi.h"

/* ---- Convolution (C3) ---- */

/*
 * pad : agrandit l'image de « marge » pixels de chaque côté et remplit les pixels ajoutés selon bord :
 *   BORD_ZERO     : 0 ;
 *   BORD_MIROIR   : f(-x, y) = f(x, y), le pixel de bord n'est pas répété ;
 *   BORD_REPLIQUE : le pixel de bord est répété.
 * Accepte 1 ou 3 canaux. Brique utilisée par convolution2d et par les filtres d'ordre du lot 2.
 * src    : image source ; marge : pixels ajoutés de chaque côté (>= 0) ; bord : règle de remplissage.
 * Retour : image (largeur + 2 marge) x (hauteur + 2 marge), même nombre de canaux, ou NULL en cas d'erreur.
 */
Image *pad(const Image *src, int marge, TdiBord bord);

/*
 * convolution2d : I'(i, j) = somme_u somme_v I(i - u, j - v) . filtre(u, v), puis division par la somme des
 * coefficients du filtre (pas de division si cette somme est nulle, cas des masques de dérivée).
 * L'image résultat a la même taille que src ; les pixels hors image sont donnés par pad(src, ..., bord).
 * src    : image 1 canal ; noyau : filtre (voir les conventions en tête de fichier) ; bord : gestion des bords.
 * Retour : image flottante de même taille, ou NULL en cas d'erreur.
 */
ImageF *convolution2d(const Image *src, const ImageF *noyau, TdiBord bord);

/*
 * convolution_partielle : comme convolution2d, mais aux bords le noyau est restreint à la portion qui tombe
 * dans l'image, et l'on divise par la somme des seuls coefficients utilisés. Aucun pixel inventé hors image.
 * Si la somme totale du noyau est nulle (dérivée), il n'y a pas de division.
 * Retour : image flottante de même taille, ou NULL en cas d'erreur.
 */
ImageF *convolution_partielle(const Image *src, const ImageF *noyau);

/* ---- Lissage (C3) ---- */

/*
 * noyau_moyenneur : matrice n x n de coefficients égaux à 1 / (n . n) (1/9 pour n = 3).
 * n      : taille, impaire et >= 1 (3, 5, 11...).
 * Retour : noyau (à libérer avec imagef_liberer), ou NULL si n est pair ou <= 0.
 */
ImageF *noyau_moyenneur(int n);

/*
 * filtre_moyenneur : convolution de src par noyau_moyenneur(n) : chaque pixel devient la moyenne de son
 * voisinage n x n.
 * Retour : image 1 canal lissée, ou NULL en cas d'erreur.
 */
Image *filtre_moyenneur(const Image *src, int n, TdiBord bord);

/*
 * noyau_gaussien : noyau taille x taille de coefficients g(x, y) = exp(-(x^2 + y^2) / (2 sigma^2)), (x, y)
 * mesurés depuis le centre, puis normalisés pour que leur somme vaille 1. Le 5 x 5 entier du cours
 * (1/98 . [1 2 3 2 1 ; 2 6 8 6 2 ; ...]) en est une approximation, avec sigma proche de 1,4.
 * taille : impaire et >= 1 ; sigma : écart-type, > 0.
 * Retour : noyau (à libérer avec imagef_liberer), ou NULL en cas d'erreur.
 */
ImageF *noyau_gaussien(int taille, double sigma);

/*
 * filtre_gaussien : convolution de src par noyau_gaussien(taille, sigma).
 * Retour : image 1 canal lissée, ou NULL en cas d'erreur.
 */
Image *filtre_gaussien(const Image *src, int taille, double sigma, TdiBord bord);

/* ---- Rehaussement (C3, C4) ---- */

/*
 * filtre_passe_haut : garde les hautes fréquences (détails, contours) avec le masque
 *   [-1 -1 -1 ; -1 8 -1 ; -1 -1 -1]   (somme nulle : 0 sur une zone uniforme).
 * Retour : image flottante signée de même taille, ou NULL en cas d'erreur.
 */
ImageF *filtre_passe_haut(const Image *src, TdiBord bord);

/*
 * accentuation_unsharp : image originale + image passe-haut, écrêtée à [0, 255]. Cela revient au masque de
 * rehaussement [-1 -1 -1 ; -1 9 -1 ; -1 -1 -1] : les contours sont accentués, les zones uniformes inchangées.
 * Retour : image 1 canal rehaussée, ou NULL en cas d'erreur.
 */
Image *accentuation_unsharp(const Image *src, TdiBord bord);

/* ---- Opérateurs de gradient (C5) ---- */

/*
 * derivee_simple : dérivées discrètes dI/dx et dI/dy.
 *   centree = 0 : masque [-1 1],   Gx(x, y) = I(x + 1, y) - I(x, y)     (idem en y) ;
 *   centree = 1 : masque [-1 0 1], Gx(x, y) = I(x + 1, y) - I(x - 1, y) (idem en y).
 * Gx > 0 quand l'intensité augmente vers la droite, Gy > 0 quand elle augmente vers le bas.
 * gx, gy : reçoivent deux images flottantes allouées (NULL en cas d'erreur).
 * Retour : TDI_OK, TDI_ERR_ARG (argument invalide) ou TDI_ERR_MEM.
 */
TdiStatus derivee_simple(const Image *src, int centree, TdiBord bord, ImageF **gx, ImageF **gy);

#endif /* LOT3_H */
