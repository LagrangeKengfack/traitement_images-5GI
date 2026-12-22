/*
 * contours.c : extrémités et fermeture des contours (cours C7, d.24-26).
 */
#include <stdlib.h>
#include "lot3_interne.h"

/* 1 si (x, y) est dans l'image et y est un pixel de contour (> 0). */
static int est_contour(const Image *img, int x, int y)
{
    return x >= 0 && y >= 0 && x < img->largeur && y < img->hauteur
           && img->data[(size_t)y * img->largeur + x] > 0;
}

/*
 * Un pixel de contour est une extrémité si ses voisins de contour (8-connexité) sont 1 ou 2, et forment un seul
 * arc continu autour de lui (2 voisins côte à côte, cas d'un contour « en escalier »). Le nombre d'arcs se compte
 * en faisant le tour des 8 voisins : chaque passage fond -> contour commence un arc.
 */
static int est_extremite(const Image *img, int x, int y)
{
    if (!est_contour(img, x, y))
        return 0;
    int voisins = 0, arcs = 0;
    for (int d = 0; d < 8; d++) {
        int v = est_contour(img, x + lot3_dx8(d), y + lot3_dy8(d));
        int precedent = est_contour(img, x + lot3_dx8(d - 1), y + lot3_dy8(d - 1));
        voisins += v;
        arcs += v && !precedent;
    }
    return (voisins == 1 || voisins == 2) && arcs == 1;
}

Image *extremites(const Image *contours)
{
    if (!lot3_gris_valide(contours))
        return NULL;
    int w = contours->largeur, h = contours->hauteur;
    Image *dst = image_creer(w, h, 1);
    if (!dst)
        return NULL;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            if (est_extremite(contours, x, y))
                dst->data[(size_t)y * w + x] = 255;
    return dst;
}

/* Direction (0..7) d'un voisin de contour de (x, y), ou -1 s'il n'y en a pas. */
static int direction_voisin(const Image *img, int x, int y)
{
    for (int d = 0; d < 8; d++)
        if (est_contour(img, x + lot3_dx8(d), y + lot3_dy8(d)))
            return d;
    return -1;
}

/*
 * Prolonge le contour depuis l'extrémité (x, y) en suivant le gradient le plus fort, dans dst.
 * À chaque pas, on regarde les 3 voisins « devant » (direction courante et ses deux voisines) : si l'un est déjà un
 * contour, la fermeture a réussi ; sinon on avance sur celui de plus forte norme. Après longueur_max pixels sans
 * rejoindre de contour, le chemin est effacé. chemin : tableau de longueur_max cases fourni par l'appelant.
 */
static void prolonger(Image *dst, const ImageF *norme, int x, int y, int longueur_max, size_t *chemin)
{
    int d0 = direction_voisin(dst, x, y);
    if (d0 < 0)
        return;
    int d = d0 + 4;                             /* on part à l'opposé du contour existant */
    int n = 0;
    for (;;) {
        int meilleur = -1;
        double g_max = -1.0;
        for (int k = -1; k <= 1; k++) {
            int dk = d + k, nx = x + lot3_dx8(dk), ny = y + lot3_dy8(dk);
            if (nx < 0 || ny < 0 || nx >= dst->largeur || ny >= dst->hauteur)
                continue;
            if (est_contour(dst, nx, ny))
                return;                         /* contour rejoint : le chemin tracé est gardé */
            double g = norme->data[(size_t)ny * norme->largeur + nx];
            if (g > g_max || (g == g_max && k == 0)) {
                g_max = g;
                meilleur = dk;
            }
        }
        if (meilleur < 0 || n == longueur_max)
            break;                              /* bord de l'image ou chemin trop long : échec */
        x += lot3_dx8(meilleur);
        y += lot3_dy8(meilleur);
        d = meilleur;
        chemin[n] = (size_t)y * dst->largeur + x;
        dst->data[chemin[n++]] = 255;
    }
    while (n > 0)
        dst->data[chemin[--n]] = 0;             /* échec : on efface le chemin */
}

Image *fermer_contours(const Image *contours, const ImageF *norme, int longueur_max)
{
    if (!lot3_gris_valide(contours) || !lot3_imagef_valide(norme) || longueur_max < 1
        || norme->largeur != contours->largeur || norme->hauteur != contours->hauteur)
        return NULL;
    int w = contours->largeur, h = contours->hauteur;
    size_t n = (size_t)w * h;
    if ((size_t)longueur_max > n)
        longueur_max = (int)n;                  /* un chemin ne peut pas dépasser l'image */

    Image *bouts = extremites(contours);
    Image *dst = image_creer(w, h, 1);
    size_t *chemin = malloc((size_t)longueur_max * sizeof *chemin);
    if (!bouts || !dst || !chemin) {
        image_liberer(bouts);
        image_liberer(dst);
        free(chemin);
        return NULL;
    }
    for (size_t p = 0; p < n; p++)
        dst->data[p] = contours->data[p] > 0 ? 255 : 0;

    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            /* Une extrémité déjà rejointe par un chemin précédent n'en est plus une : on la saute. */
            if (bouts->data[(size_t)y * w + x] && est_extremite(dst, x, y))
                prolonger(dst, norme, x, y, longueur_max, chemin);

    free(chemin);
    image_liberer(bouts);
    return dst;
}
