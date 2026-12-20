#include <math.h>
#include <stdlib.h>
#include "lot4.h"

/* valeur_dedans : valeur du masque a distance <= d0 du centre ; valeur_dehors : ailleurs. */
static ImageF *masque_disque(int largeur, int hauteur, double d0, double valeur_dedans, double valeur_dehors)
{
    if (largeur <= 0 || hauteur <= 0 || d0 < 0.0)
        return NULL;
    ImageF *m = imagef_creer(largeur, hauteur);
    if (!m)
        return NULL;
    int cx = largeur / 2, cy = hauteur / 2;
    for (int y = 0; y < hauteur; y++)
        for (int x = 0; x < largeur; x++)
            m->data[(size_t)y * largeur + x] =
                hypot((double)(x - cx), (double)(y - cy)) <= d0 ? valeur_dedans : valeur_dehors;
    return m;
}

ImageF *masque_passe_bas_ideal(int largeur, int hauteur, double d0)
{
    return masque_disque(largeur, hauteur, d0, 1.0, 0.0);
}

ImageF *masque_passe_haut_ideal(int largeur, int hauteur, double d0)
{
    return masque_disque(largeur, hauteur, d0, 0.0, 1.0);
}

ImageF *filtrer_frequentiel(const ImageF *img, const ImageF *masque)
{
    if (!img || !img->data || !masque || !masque->data)
        return NULL;
    if (img->largeur != masque->largeur || img->hauteur != masque->hauteur)
        return NULL;
    ImageC *spec = fft2d(img);            /* NULL si les dimensions ne sont pas des puissances de 2 */
    if (!spec)
        return NULL;
    if (fftshift(spec) != TDI_OK) {
        imagec_liberer(spec);
        return NULL;
    }
    size_t n = (size_t)spec->largeur * (size_t)spec->hauteur;
    for (size_t i = 0; i < n; i++) {
        spec->re[i] *= masque->data[i];
        spec->im[i] *= masque->data[i];
    }
    if (ifftshift(spec) != TDI_OK) {
        imagec_liberer(spec);
        return NULL;
    }
    ImageF *out = ifft2d(spec);
    imagec_liberer(spec);
    return out;
}

ImageF *rehaussement_frequentiel(const ImageF *img, const ImageF *masque_passe_haut, double gain)
{
    ImageF *haut = filtrer_frequentiel(img, masque_passe_haut);
    if (!haut)
        return NULL;
    size_t n = (size_t)img->largeur * (size_t)img->hauteur;
    for (size_t i = 0; i < n; i++) {
        double v = img->data[i] + gain * haut->data[i];
        haut->data[i] = v < 0.0 ? 0.0 : (v > 255.0 ? 255.0 : v);
    }
    return haut;
}

/* Met a 0 les pixels du spectre a distance <= rayon du point (px, py). */
static void annuler_disque(ImageC *spec, int px, int py, double rayon)
{
    for (int y = 0; y < spec->hauteur; y++) {
        for (int x = 0; x < spec->largeur; x++) {
            if (hypot((double)(x - px), (double)(y - py)) <= rayon) {
                size_t i = (size_t)y * spec->largeur + x;
                spec->re[i] = 0.0;
                spec->im[i] = 0.0;
            }
        }
    }
}

TdiStatus filtre_notch(ImageC *spec, const int *dx, const int *dy, int n, double rayon)
{
    if (!spec || !spec->re || !spec->im || n < 0 || rayon < 0.0 || (n > 0 && (!dx || !dy)))
        return TDI_ERR_ARG;
    int cx = spec->largeur / 2, cy = spec->hauteur / 2;
    for (int k = 0; k < n; k++) {
        annuler_disque(spec, cx + dx[k], cy + dy[k], rayon);
        annuler_disque(spec, cx - dx[k], cy - dy[k], rayon);
    }
    return TDI_OK;
}
