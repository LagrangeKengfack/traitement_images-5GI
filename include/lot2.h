/*
 * lot2.h : déclarations des fonctions du lot 2 (histogrammes, transformations
 * ponctuelles, filtres d'ordre, bruit, transformée de Hough, images de test).
 */
#ifndef LOT2_H
#define LOT2_H

#include "tdi.h"

/* Nombre de niveaux de gris pour une image 8 bits (valeurs de 0 à 255). */
#define TDI_NIVEAUX_GRIS 256

/* -------------------------------------------------------------------------- */
/* Histogrammes (chapitre 2)                                                  */
/* -------------------------------------------------------------------------- */

/*
 * Calcule l'histogramme d'un canal de l'image (cours C2 d.2) :
 *   H(k) = nombre de pixels ayant la valeur k, pour k dans [0, 255].
 *
 * Paramètres :
 *   img   : image source valide (1 ou 3 canaux).
 *   canal : indice du canal à analyser (0 pour une image en niveaux de gris,
 *           0/1/2 pour R/V/B sur une image couleur).
 *   hist  : tableau de sortie de taille TDI_NIVEAUX_GRIS (rempli à partir de 0).
 *
 * Retour :
 *   TDI_OK en cas de succès, TDI_ERR_ARG si un pointeur est NULL ou si canal
 *   est hors plage, TDI_ERR_DIM si les dimensions ou le nombre de canaux sont
 *   invalides.
 */
TdiStatus histogramme(const Image *img, int canal, size_t hist[TDI_NIVEAUX_GRIS]);

/*
 * Normalise un histogramme (cours C2 d.21) :
 *   h_n(i) = h(i) / Nbp, pour i dans [0, 255].
 *
 * Paramètres :
 *   hist      : histogramme brut d'entrée (TDI_NIVEAUX_GRIS cases).
 *   nb_pixels : nombre total de pixels Nbp (doit être > 0).
 *   hist_n    : tableau de sortie de taille TDI_NIVEAUX_GRIS contenant les
 *               fréquences normalisées dans [0, 1].
 *
 * Retour :
 *   TDI_OK en cas de succès, TDI_ERR_ARG si un pointeur est NULL ou si
 *   nb_pixels == 0.
 */
TdiStatus histogramme_normalise(const size_t hist[TDI_NIVEAUX_GRIS],
                                size_t nb_pixels,
                                double hist_n[TDI_NIVEAUX_GRIS]);

/*
 * Calcule l'histogramme cumulé normalisé (cours C2 d.21) :
 *   C(i) = somme pour j = 0..i de h_n(j), pour i dans [0, 255].
 *
 * Paramètres :
 *   hist_n : histogramme normalisé d'entrée (TDI_NIVEAUX_GRIS cases).
 *   hist_c : tableau de sortie de taille TDI_NIVEAUX_GRIS (peut être identique
 *            à hist_n pour un calcul en place).
 *
 * Retour :
 *   TDI_OK en cas de succès, TDI_ERR_ARG si un pointeur est NULL.
 */
TdiStatus histogramme_cumule(const double hist_n[TDI_NIVEAUX_GRIS],
                             double hist_c[TDI_NIVEAUX_GRIS]);

/*
 * Égalisation globale d'histogramme (cours C2 d.20-23) :
 *   f'(x, y) = C(f(x, y)) * 255, arrondi à l'entier le plus proche dans [0, 255].
 * Sur une image couleur (3 canaux), l'égalisation est appliquée à chaque canal
 * indépendamment.
 *
 * Paramètres :
 *   img : image source valide (1 ou 3 canaux).
 *
 * Retour :
 *   Nouvelle image allouée de mêmes dimensions et nombre de canaux (à libérer
 *   avec image_liberer), ou NULL en cas d'erreur.
 */
Image *egalisation(const Image *img);

/*
 * Égalisation locale d'histogramme sur une fenêtre carrée centrée sur chaque
 * pixel (cours C2 d.24, ex. fenêtre 7x7).
 * Pour chaque pixel, la valeur de sortie est C_local(f(x, y)) * 255, où
 * C_local est l'histogramme cumulé normalisé calculé sur la fenêtre locale.
 * Sur une image couleur (3 canaux), le traitement est appliqué à chaque canal
 * indépendamment.
 *
 * Paramètres :
 *   img            : image source valide (1 ou 3 canaux).
 *   taille_fenetre : côté de la fenêtre carrée (entier impair >= 1, ex. 7).
 *   bord           : gestion des pixels hors image (BORD_ZERO, BORD_MIROIR ou
 *                    BORD_REPLIQUE).
 *
 * Retour :
 *   Nouvelle image allouée de mêmes dimensions et nombre de canaux (à libérer
 *   avec image_liberer), ou NULL en cas d'erreur.
 */
Image *egalisation_locale(const Image *img, int taille_fenetre, TdiBord bord);

/* -------------------------------------------------------------------------- */
/* Statistiques (chapitre 2)                                                  */
/* -------------------------------------------------------------------------- */

/*
 * Calcule la luminance (brillance) de l'image (cours C2 d.4) :
 *   Moyenne de tous les niveaux de l'image.
 *
 * Paramètres :
 *   img : image source valide (1 ou 3 canaux).
 *
 * Retour :
 *   Moyenne dans [0, 255], ou -1.0 si l'image est invalide.
 */
double luminance(const Image *img);

/*
 * Calcule le contraste par écart-type des niveaux de gris (cours C2 d.5) :
 *   C = sqrt( (1 / N) * somme (f(x, y) - Moy)^2 ).
 *
 * Paramètres :
 *   img : image source valide (1 ou 3 canaux).
 *
 * Retour :
 *   Écart-type (>= 0.0), ou -1.0 si l'image est invalide.
 */
double contraste_ecart_type(const Image *img);

/*
 * Calcule le contraste par variation entre niveaux min et max (cours C2 d.5) :
 *   C = (max - min) / (max + min).
 * Retourne 0.0 si l'image est entièrement noire (max + min == 0).
 *
 * Paramètres :
 *   img : image source valide (1 ou 3 canaux).
 *
 * Retour :
 *   Contraste dans [0, 1], ou -1.0 si l'image est invalide.
 */
double contraste_min_max(const Image *img);

/*
 * Calcule la dynamique de l'image (cours C2 d.3, d.18) :
 *   Dynamique = [valeur_min, valeur_max].
 *
 * Paramètres :
 *   img        : image source valide (1 ou 3 canaux).
 *   valeur_min : pointeur de sortie recevant la valeur minimale.
 *   valeur_max : pointeur de sortie recevant la valeur maximale.
 *
 * Retour :
 *   TDI_OK en cas de succès, TDI_ERR_ARG si un pointeur est NULL,
 *   TDI_ERR_DIM si les dimensions ou le nombre de canaux sont invalides.
 */
TdiStatus dynamique(const Image *img, uint8_t *valeur_min, uint8_t *valeur_max);

/* -------------------------------------------------------------------------- */
/* Transformations ponctuelles (chapitre 2)                                   */
/* -------------------------------------------------------------------------- */

/*
 * Applique une table de correspondance (LUT) à l'image (cours C2 d.11) :
 *   I'(i, j) = LUT[I(i, j)].
 * Sur une image couleur (3 canaux), la LUT est appliquée à chaque canal.
 *
 * Paramètres :
 *   img : image source valide (1 ou 3 canaux).
 *   lut : table de correspondance de taille TDI_NIVEAUX_GRIS.
 *
 * Retour :
 *   Nouvelle image allouée de mêmes dimensions et nombre de canaux (à libérer
 *   avec image_liberer), ou NULL en cas d'erreur.
 */
Image *appliquer_lut(const Image *img, const uint8_t lut[TDI_NIVEAUX_GRIS]);

#endif /* LOT2_H */
