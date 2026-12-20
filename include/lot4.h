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

/* ---- Transformee de Fourier rapide 2D ---- */

/*
 * fft2d : FFT 2D (FFT 1D sur chaque ligne, puis sur chaque colonne). L'origine (frequence zero) est en (0, 0) ;
 * utiliser fftshift pour la placer au centre.
 * img    : image reelle dont la largeur et la hauteur sont des puissances de 2 (sinon utiliser pad_puissance_de_2).
 * Retour : spectre complexe (a liberer avec imagec_liberer), ou NULL en cas d'erreur (argument NULL, dimensions
 *          qui ne sont pas des puissances de 2, memoire).
 */
ImageC *fft2d(const ImageF *img);

/*
 * ifft2d : FFT 2D inverse. Le spectre doit etre dans l'ordre de fft2d (origine en (0, 0)) : appeler ifftshift avant
 * si le spectre a ete centre.
 * spec   : spectre complexe dont la largeur et la hauteur sont des puissances de 2.
 * Retour : partie reelle de l'image reconstruite (a liberer avec imagef_liberer), ou NULL en cas d'erreur.
 */
ImageF *ifft2d(const ImageC *spec);

/* ---- Recentrage du spectre ---- */

/*
 * fftshift : echange les quadrants du spectre (en place) pour amener la frequence zero au centre, en
 * (largeur/2, hauteur/2). Hautes frequences : loin du centre ; basses frequences : pres du centre.
 * Retour : TDI_OK ou TDI_ERR_ARG (spectre NULL) ou TDI_ERR_MEM.
 */
TdiStatus fftshift(ImageC *spec);

/* ifftshift : operation inverse de fftshift (a appeler avant ifft2d sur un spectre centre). Memes codes de retour. */
TdiStatus ifftshift(ImageC *spec);

/* ---- Analyse spectrale ---- */

/*
 * module : norme du spectre, |F(u,v)| = racine(Reel^2 + Imag^2).
 * Retour : image flottante de meme taille (a liberer avec imagef_liberer), ou NULL en cas d'erreur.
 */
ImageF *module(const ImageC *spec);

/*
 * phase : phase du spectre, atan2(Imag, Reel), en radians dans [-pi, pi].
 * Retour : image flottante de meme taille (a liberer avec imagef_liberer), ou NULL en cas d'erreur.
 */
ImageF *phase(const ImageC *spec);

/*
 * spectre_log : spectre rehausse pour l'affichage, log(1 + |F(u,v)|).
 * Retour : image flottante de meme taille (a liberer avec imagef_liberer), ou NULL en cas d'erreur.
 */
ImageF *spectre_log(const ImageC *spec);

/*
 * energie_par_rayon : part de l'energie du spectre (somme de |F|^2) contenue dans le disque de rayon r centre sur la
 * frequence zero, pour r = 0, 1, ..., nb - 1. Permet de retrouver les bandes de frequences "90 %, 95 %, 99 %...".
 * spec   : spectre CENTRE (apres fftshift).
 * profil : tableau de nb valeurs, rempli avec la fraction cumulee d'energie dans [0, 1] (croissante en r).
 * nb     : nombre de rayons demandes (> 0).
 * Retour : TDI_OK, ou TDI_ERR_ARG (pointeur NULL, nb <= 0), ou TDI_ERR_MEM. Si l'energie totale est nulle, profil = 0.
 */
TdiStatus energie_par_rayon(const ImageC *spec, double *profil, int nb);

/* ---- Filtrage frequentiel ---- */

/*
 * masque_passe_bas_ideal : masque centre (frequence zero en (largeur/2, hauteur/2)) valant 1 pour les pixels situes a
 * une distance <= d0 du centre (basses frequences conservees), 0 ailleurs.
 * largeur, hauteur : dimensions du masque (celles du spectre a filtrer) ; d0 : rayon de coupure, >= 0.
 * Retour : masque flottant (a liberer avec imagef_liberer), ou NULL si arguments invalides.
 */
ImageF *masque_passe_bas_ideal(int largeur, int hauteur, double d0);

/* masque_passe_haut_ideal : complement du precedent : 0 a distance <= d0 du centre, 1 ailleurs (hautes frequences). */
ImageF *masque_passe_haut_ideal(int largeur, int hauteur, double d0);

/*
 * filtrer_frequentiel : filtrage dans le domaine frequentiel : FFT, centrage, multiplication par le masque,
 * decentrage, FFT inverse (le filtrage spectral est une multiplication, contrairement a la convolution spatiale).
 * img    : image dont la largeur et la hauteur sont des puissances de 2 (voir pad_puissance_de_2).
 * masque : masque CENTRE de meme taille que img (voir masque_passe_bas_ideal, masque_passe_haut_ideal).
 * Retour : image filtree, meme taille, valeurs non bornees (a liberer avec imagef_liberer), ou NULL en cas d'erreur.
 */
ImageF *filtrer_frequentiel(const ImageF *img, const ImageF *masque);

/*
 * rehaussement_frequentiel : rehaussement de contraste = image originale + gain * image filtree passe-haut, resultat
 * ecrete a [0, 255]. Avec gain = 1 : image originale + image passe-haut, comme dans le cours.
 * img, masque_passe_haut : comme pour filtrer_frequentiel (le masque doit etre un passe-haut).
 * Retour : image rehaussee (a liberer avec imagef_liberer), ou NULL en cas d'erreur.
 */
ImageF *rehaussement_frequentiel(const ImageF *img, const ImageF *masque_passe_haut, double gain);

/*
 * filtre_notch : filtre "coupe-bande" ponctuel : annule (met a 0) des pics du spectre, par exemple pour supprimer un
 * bruit periodique. Chaque pic est donne par son decalage (dx, dy) par rapport a la frequence zero ; le pic symetrique
 * (-dx, -dy) est annule aussi, car le spectre d'une image reelle est symetrique. Tous les pixels situes a une distance
 * <= rayon de chaque pic sont mis a 0.
 * spec   : spectre CENTRE (apres fftshift), modifie en place.
 * dx, dy : tableaux de n decalages entiers (ne pas inclure (0, 0), qui est la composante continue).
 * rayon  : rayon des disques annules, >= 0.
 * Retour : TDI_OK, ou TDI_ERR_ARG (pointeur NULL, n < 0, rayon < 0).
 */
TdiStatus filtre_notch(ImageC *spec, const int *dx, const int *dy, int n, double rayon);

/* ---- Morphologie mathematique (images binaires : objet > 0, fond = 0) ---- */

typedef enum {
    ELEM_CROIX,   /* connexite 4 : pixels a distance D4 <= rayon (forme de croix / losange) */
    ELEM_CARRE    /* connexite 8 : pixels a distance D8 <= rayon (carre) */
} ElemType;

/*
 * element_structurant : cree un element structurant de taille (2*rayon+1) x (2*rayon+1), 1 canal, dont l'origine est
 * le pixel central. Les pixels appartenant a l'element valent 255, les autres 0.
 * rayon = 1 : croix 3x3 (4-voisins) ou carre 3x3 (8-voisins).
 * Retour : element (a liberer avec image_liberer), ou NULL si rayon < 0 ou type inconnu.
 */
Image *element_structurant(ElemType type, int rayon);

/*
 * erosion : un pixel reste objet seulement si TOUS les pixels de l'element structurant (centre sur lui) sont objet.
 * img    : image binaire a 1 canal (objet > 0).
 * elem   : element structurant a 1 canal, de largeur et hauteur impaires (voir element_structurant).
 * bord   : valeur des pixels hors image (BORD_ZERO = fond, BORD_MIROIR, BORD_REPLIQUE).
 * Retour : image binaire 0 / 255 (a liberer avec image_liberer), ou NULL en cas d'erreur.
 */
Image *erosion(const Image *img, const Image *elem, TdiBord bord);

/*
 * dilatation : un pixel devient objet si AU MOINS UN pixel de l'element structurant (centre sur lui) est objet.
 * Memes parametres et memes retours que erosion.
 */
Image *dilatation(const Image *img, const Image *elem, TdiBord bord);

/* ouverture : erosion puis dilatation (supprime les petits objets et le bruit, lisse les contours). */
Image *ouverture(const Image *img, const Image *elem, TdiBord bord);

/* fermeture : dilatation puis erosion (bouche les petits trous et relie les objets proches). */
Image *fermeture(const Image *img, const Image *elem, TdiBord bord);

/*
 * gradient_interne : contour interieur = image originale - image erodee (pixels objet qui ont disparu a l'erosion).
 * Memes parametres et memes retours que erosion ; le resultat est en 0 / 255.
 */
Image *gradient_interne(const Image *img, const Image *elem, TdiBord bord);

/* gradient_externe : contour exterieur = image dilatee - image originale. Memes parametres que erosion ; resultat 0 / 255. */
Image *gradient_externe(const Image *img, const Image *elem, TdiBord bord);

/* gradient_morphologique : image dilatee - image erodee (contour epais, interieur + exterieur). Meme interface. */
Image *gradient_morphologique(const Image *img, const Image *elem, TdiBord bord);

#endif /* LOT4_H */
