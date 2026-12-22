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

/*
 * roberts : gradient diagonal par les deux masques 2 x 2 du cours
 *   G1 = [1 0 ; 0 -1] : G1(x, y) = I(x, y) - I(x + 1, y + 1) ;
 *   G2 = [0 1 ; -1 0] : G2(x, y) = I(x + 1, y) - I(x, y + 1).
 * g1, g2 : reçoivent deux images flottantes allouées (NULL en cas d'erreur).
 * Retour : TDI_OK, TDI_ERR_ARG ou TDI_ERR_MEM.
 */
TdiStatus roberts(const Image *src, TdiBord bord, ImageF **g1, ImageF **g2);

/*
 * prewitt : masques 3 x 3 « moyenneur x dérivée »
 *   Gx = [-1 0 1 ; -1 0 1 ; -1 0 1],  Gy = [-1 -1 -1 ; 0 0 0 ; 1 1 1].
 * Mêmes paramètres et retours que derivee_simple.
 */
TdiStatus prewitt(const Image *src, TdiBord bord, ImageF **gx, ImageF **gy);

/*
 * sobel : masques 3 x 3 « gaussienne x dérivée » (poids 1-2-1)
 *   Gx = [-1 0 1 ; -2 0 2 ; -1 0 1],  Gy = [-1 -2 -1 ; 0 0 0 ; 1 2 1].
 * Mêmes paramètres et retours que derivee_simple.
 */
TdiStatus sobel(const Image *src, TdiBord bord, ImageF **gx, ImageF **gy);

/*
 * isotropique : variante de Sobel où le poids central vaut racine(2), pour que la réponse dépende moins de
 * l'orientation du contour (Gonzalez & Woods) :
 *   Gx = [-1 0 1 ; -r 0 r ; -1 0 1],  Gy = [-1 -r -1 ; 0 0 0 ; 1 r 1],  r = racine(2).
 * Mêmes paramètres et retours que derivee_simple.
 */
TdiStatus isotropique(const Image *src, TdiBord bord, ImageF **gx, ImageF **gy);

/*
 * norme_gradient : |G| = racine(Gx^2 + Gy^2), ou son approximation |Gx| + |Gy| si approximation != 0.
 * gx, gy : composantes du gradient, de mêmes dimensions.
 * Retour : image flottante (>= 0), ou NULL en cas d'erreur (argument NULL, dimensions différentes).
 */
ImageF *norme_gradient(const ImageF *gx, const ImageF *gy, int approximation);

/*
 * direction_gradient : theta = arctan(Gy / Gx), calculée avec atan2(Gy, Gx) pour avoir le bon quadrant.
 * Résultat en radians dans [-pi, pi] ; 0 = intensité croissante vers la droite, pi/2 = vers le bas.
 * Là où le gradient est nul (zone uniforme), la direction vaut 0 par convention.
 * Retour : image flottante, ou NULL en cas d'erreur (argument NULL, dimensions différentes).
 */
ImageF *direction_gradient(const ImageF *gx, const ImageF *gy);

/*
 * seuiller_gradient : un pixel est un contour (255) si |G| > seuil, sinon fond (0). Ex. S = 25 ou S = 60.
 * Retour : image binaire 1 canal, ou NULL en cas d'erreur.
 */
Image *seuiller_gradient(const ImageF *norme, double seuil);

/* ---- Laplacien (C5) ---- */

/*
 * laplacien : dérivée seconde, nabla^2 I = d2I/dx2 + d2I/dy2, par l'un des deux masques du cours
 *   voisinage = 4 : [0 1 0 ; 1 -4 1 ; 0 1 0] ;   voisinage = 8 : [1 1 1 ; 1 -8 1 ; 1 1 1].
 * Retour : image flottante signée, ou NULL en cas d'erreur (voisinage autre que 4 ou 8...).
 */
ImageF *laplacien(const Image *src, int voisinage, TdiBord bord);

/*
 * passages_par_zero : les contours sont les passages par zéro du laplacien.
 * Il y a passage par zéro entre deux pixels voisins (horizontaux ou verticaux) de signes strictement opposés ;
 * on marque celui des deux dont la valeur est la plus proche de 0 (le premier en cas d'égalité). Un pixel nul
 * dont les deux voisins opposés (gauche/droite ou haut/bas) sont de signes opposés est aussi marqué.
 * Le saut de valeur entre les deux pixels doit dépasser seuil (0 : tous les passages ; plus grand : ignore
 * les petites oscillations du bruit).
 * Retour : image binaire 1 canal (255 = contour), ou NULL en cas d'erreur.
 */
Image *passages_par_zero(const ImageF *lap, double seuil);

/* ---- Détecteur de Canny et hystérésis (C5, C7) ---- */

/*
 * suppression_non_maxima : ne garde que les maxima locaux de |G| dans la direction du gradient, pour obtenir
 * des contours de 1 pixel. La direction est arrondie à 0, 45, 90 ou 135 degrés ; un pixel est gardé s'il est
 * strictement plus fort que son voisin « arrière » et au moins aussi fort que son voisin « avant » (un plateau
 * de deux pixels égaux ne garde ainsi qu'un pixel). Hors image, la norme vaut 0.
 * norme, direction : sorties de norme_gradient et direction_gradient (mêmes dimensions).
 * Retour : image flottante (norme conservée sur les maxima, 0 ailleurs), ou NULL en cas d'erreur.
 */
ImageF *suppression_non_maxima(const ImageF *norme, const ImageF *direction);

/*
 * seuillage_hysteresis : seuillage à deux seuils.
 *   (1) les pixels de norme > seuil_haut sont des contours sûrs ;
 *   (2) on y ajoute, de proche en proche, les pixels de norme > seuil_bas connectés (8-connexité) à un contour.
 * Un pixel faible isolé (non relié à un pixel fort) est donc éliminé.
 * norme      : en général la sortie de suppression_non_maxima ; seuil_bas <= seuil_haut.
 * Retour     : image binaire 1 canal (255 = contour), ou NULL en cas d'erreur.
 */
Image *seuillage_hysteresis(const ImageF *norme, double seuil_bas, double seuil_haut);

/*
 * canny : détecteur de contours de Canny, chaîne complète :
 *   (1) lissage gaussien (noyau de taille 2 ceil(3 sigma) + 1) ; (2) gradient de Sobel, norme et direction ;
 *   (3) suppression_non_maxima ; (4) seuillage_hysteresis(seuil_bas, seuil_haut).
 * Les bords sont traités en miroir à chaque étape.
 * src : image 1 canal ; sigma : écart-type du lissage (> 0) ; seuils appliqués à la norme de Sobel.
 * Retour : image binaire 1 canal de contours fins (255), ou NULL en cas d'erreur.
 */
Image *canny(const Image *src, double sigma, double seuil_bas, double seuil_haut);

/* ---- Post-traitement des contours (C7) ---- */

/*
 * extremites : détecte les extrémités d'un contour de 1 pixel d'épaisseur (point de départ de la fermeture).
 * Un pixel de contour est une extrémité s'il a 1 ou 2 voisins de contour (8-connexité) et que ces voisins
 * forment un seul arc autour de lui (2 voisins côte à côte : contour « en escalier »). Un pixel isolé n'en est pas.
 * contours : image binaire 1 canal (contour = pixel > 0).
 * Retour   : image binaire 1 canal (255 = extrémité), ou NULL en cas d'erreur.
 */
Image *extremites(const Image *contours);

/*
 * fermer_contours : relie les extrémités des contours par le chemin de gradient le plus fort.
 * Depuis chaque extrémité, on avance à l'opposé du contour existant ; à chaque pas, parmi les 3 voisins situés
 * devant (direction courante et ses deux voisines à 45°), on rejoint un contour s'il y en a un, sinon on avance
 * sur celui de plus forte norme. Le chemin ajouté a 1 pixel d'épaisseur. S'il n'a rejoint aucun contour après
 * longueur_max pixels (ou au bord de l'image), il est effacé.
 * contours     : image binaire 1 canal ; norme : norme du gradient, mêmes dimensions ; longueur_max >= 1.
 * Retour       : image binaire 1 canal (255 = contour, fermetures comprises), ou NULL en cas d'erreur.
 */
Image *fermer_contours(const Image *contours, const ImageF *norme, int longueur_max);

#endif /* LOT3_H */
