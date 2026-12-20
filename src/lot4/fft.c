#include <math.h>
#include <stdlib.h>
#include "lot4.h"

#define TDI_PI 3.14159265358979323846

static int est_puissance_de_2(int n)
{
    return n > 0 && (n & (n - 1)) == 0;
}

/* Coeur de la FFT : signe = -1 pour la directe, +1 pour l'inverse (sans le facteur 1/n). */
static void fft_coeur(double *re, double *im, int n, int signe)
{
    /* Permutation par inversion de bits. */
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j) {
            double t = re[i]; re[i] = re[j]; re[j] = t;
            t = im[i]; im[i] = im[j]; im[j] = t;
        }
    }
    /* Papillons : blocs de taille 2, 4, 8, ... n. */
    for (int len = 2; len <= n; len <<= 1) {
        int demi = len / 2;
        double ang = signe * 2.0 * TDI_PI / len;
        for (int i = 0; i < n; i += len) {
            for (int k = 0; k < demi; k++) {
                double wr = cos(ang * k), wi = sin(ang * k);
                int a = i + k, b = i + k + demi;
                double tr = re[b] * wr - im[b] * wi;
                double ti = re[b] * wi + im[b] * wr;
                re[b] = re[a] - tr;
                im[b] = im[a] - ti;
                re[a] += tr;
                im[a] += ti;
            }
        }
    }
}

TdiStatus fft1d(double *re, double *im, int n)
{
    if (!re || !im)
        return TDI_ERR_ARG;
    if (!est_puissance_de_2(n))
        return TDI_ERR_DIM;
    fft_coeur(re, im, n, -1);
    return TDI_OK;
}

TdiStatus ifft1d(double *re, double *im, int n)
{
    if (!re || !im)
        return TDI_ERR_ARG;
    if (!est_puissance_de_2(n))
        return TDI_ERR_DIM;
    fft_coeur(re, im, n, +1);
    for (int i = 0; i < n; i++) {
        re[i] /= n;
        im[i] /= n;
    }
    return TDI_OK;
}

ImageC *imagec_creer(int largeur, int hauteur)
{
    if (largeur <= 0 || hauteur <= 0)
        return NULL;
    ImageC *img = malloc(sizeof *img);
    if (!img)
        return NULL;
    size_t n = (size_t)largeur * (size_t)hauteur;
    img->largeur = largeur;
    img->hauteur = hauteur;
    img->re = calloc(n, sizeof *img->re);
    img->im = calloc(n, sizeof *img->im);
    if (!img->re || !img->im) {
        free(img->re);
        free(img->im);
        free(img);
        return NULL;
    }
    return img;
}

void imagec_liberer(ImageC *img)
{
    if (!img)
        return;
    free(img->re);
    free(img->im);
    free(img);
}

/* Plus petite puissance de 2 >= n (0 si depassement). */
static int puissance_de_2_superieure(int n)
{
    int p = 1;
    while (p < n) {
        if (p > (1 << 29))
            return 0;
        p <<= 1;
    }
    return p;
}

ImageF *pad_puissance_de_2(const ImageF *img)
{
    if (!img || !img->data)
        return NULL;
    int w = puissance_de_2_superieure(img->largeur);
    int h = puissance_de_2_superieure(img->hauteur);
    if (w == 0 || h == 0)
        return NULL;
    ImageF *out = imagef_creer(w, h);
    if (!out)
        return NULL;
    for (int y = 0; y < img->hauteur; y++)
        for (int x = 0; x < img->largeur; x++)
            out->data[y * w + x] = img->data[y * img->largeur + x];
    return out;
}
