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

/* -------------------------------------------------------------------------
 * Seuillage (thresholding)
 * Produit une image binaire (0 ou 255) à 1 canal depuis une image en niveaux
 * de gris (canaux == 1). Les pixels >= seuil deviennent 255, les autres 0.
 * seuil_global  : seuil fixe fourni par l'utilisateur.
 * seuil_otsu    : calcule automatiquement le seuil optimal (méthode d'Otsu).
 * ------------------------------------------------------------------------- */
TdiStatus seuillage_global(const Image *src, Image *dst, uint8_t seuil);
TdiStatus seuillage_otsu(const Image *src, Image *dst);

/* -------------------------------------------------------------------------
 * K-means (segmentation par regroupement)
 * Segmente une image en niveaux de gris (canaux == 1) en k classes.
 * Chaque pixel de dst reçoit l'indice de sa classe (0 .. k-1) * (255/(k-1))
 * pour rester visible sur 8 bits.
 * max_iter : nombre maximal d'itérations (arrêt anticipé si convergence).
 * ------------------------------------------------------------------------- */
TdiStatus kmeans(const Image *src, Image *dst, int k, int max_iter);

/* -------------------------------------------------------------------------
 * Croissance de régions (region growing)
 * Partant du pixel graine (gx, gy), étend la région aux pixels voisins (4-voisinage)
 * dont la valeur en niveaux de gris est à ± tolerance de la graine.
 * dst doit être une image 1 canal de mêmes dimensions que src.
 * Les pixels de la région sont mis à 255, les autres restent à 0.
 * ------------------------------------------------------------------------- */
TdiStatus croissance_regions(const Image *src, Image *dst,
                              int gx, int gy, uint8_t tolerance);

/* -------------------------------------------------------------------------
 * Voisinage (neighbourhood accessors)
 * Retourne la liste des coordonnées des voisins d'un pixel (x, y).
 * voisins_4 : 4-voisinage (N, S, E, O).
 * voisins_8 : 8-voisinage (N, NE, E, SE, S, SO, O, NO).
 * Les tableaux xs[] et ys[] doivent avoir au moins 4 (resp. 8) éléments.
 * *nb reçoit le nombre effectif de voisins valides (bords exclus).
 * ------------------------------------------------------------------------- */
void voisins_4(int x, int y, int largeur, int hauteur,
               int xs[], int ys[], int *nb);
void voisins_8(int x, int y, int largeur, int hauteur,
               int xs[], int ys[], int *nb);

/* -------------------------------------------------------------------------
 * Étiquetage (connected component labeling) — algorithme two-pass
 * src  : image binaire 1 canal (0 = fond, >0 = objet).
 * dst  : image 1 canal de mêmes dimensions ; chaque composante connexe reçoit
 *        un label unique (1, 2, …). Le fond reste à 0.
 * *nb_labels reçoit le nombre de composantes trouvées.
 * Connexité choisie : 4-voisinage.
 * ------------------------------------------------------------------------- */
TdiStatus etiquetage(const Image *src, Image *dst, int *nb_labels);

/* -------------------------------------------------------------------------
 * Code de Freeman (chain code)
 * Extrait le contour d'un objet binaire (src : 1 canal, pixels objet > 0)
 * en partant du premier pixel objet rencontré en balayage ligne par ligne.
 * Le contour est encodé en 8-connexité (directions 0..7, convention standard).
 *   0=E, 1=NE, 2=N, 3=NO, 4=O, 5=SO, 6=S, 7=SE
 * *code    : tableau alloué par la fonction (à libérer par l'appelant).
 * *longueur: nombre de codes dans le tableau.
 * ------------------------------------------------------------------------- */
TdiStatus freeman(const Image *src, int **code, int *longueur);

/* -------------------------------------------------------------------------
 * Division-Fusion (split-merge / quadtree)
 * Segmente src (image 1 canal) par approche quadtree :
 *   - divise récursivement les blocs dont l'écart-type dépasse seuil_ecart.
 *   - fusionne les blocs adjacents dont les moyennes diffèrent de moins de
 *     seuil_fusion.
 * dst : image 1 canal, chaque pixel reçoit la moyenne de son bloc final.
 * min_taille : taille minimale d'un bloc (arrêt de la subdivision).
 * ------------------------------------------------------------------------- */
TdiStatus division_fusion(const Image *src, Image *dst,
                           double seuil_ecart, double seuil_fusion,
                           int min_taille);

#endif /* TDI_H */
