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

/* FFT 2D en place sur des tableaux w x h : lignes puis colonnes. signe : -1 directe, +1 inverse (sans 1/(w*h)). */
static int fft2d_coeur(double *re, double *im, int w, int h, int signe)
{
    for (int y = 0; y < h; y++)
        fft_coeur(re + (size_t)y * w, im + (size_t)y * w, w, signe);

    double *tre = malloc((size_t)h * sizeof *tre);
    double *tim = malloc((size_t)h * sizeof *tim);
    if (!tre || !tim) {
        free(tre);
        free(tim);
        return 0;
    }
    for (int x = 0; x < w; x++) {
        for (int y = 0; y < h; y++) {
            tre[y] = re[(size_t)y * w + x];
            tim[y] = im[(size_t)y * w + x];
        }
        fft_coeur(tre, tim, h, signe);
        for (int y = 0; y < h; y++) {
            re[(size_t)y * w + x] = tre[y];
            im[(size_t)y * w + x] = tim[y];
        }
    }
    free(tre);
    free(tim);
    return 1;
}

ImageC *fft2d(const ImageF *img)
{
    if (!img || !img->data)
        return NULL;
    if (!est_puissance_de_2(img->largeur) || !est_puissance_de_2(img->hauteur))
        return NULL;
    ImageC *spec = imagec_creer(img->largeur, img->hauteur);
    if (!spec)
        return NULL;
    size_t n = (size_t)img->largeur * (size_t)img->hauteur;
    for (size_t i = 0; i < n; i++)
        spec->re[i] = img->data[i];
    if (!fft2d_coeur(spec->re, spec->im, spec->largeur, spec->hauteur, -1)) {
        imagec_liberer(spec);
        return NULL;
    }
    return spec;
}

ImageF *ifft2d(const ImageC *spec)
{
    if (!spec || !spec->re || !spec->im)
        return NULL;
    int w = spec->largeur, h = spec->hauteur;
    if (!est_puissance_de_2(w) || !est_puissance_de_2(h))
        return NULL;
    size_t n = (size_t)w * (size_t)h;
    ImageF *out = imagef_creer(w, h);
    double *im = malloc(n * sizeof *im);
    if (!out || !im) {
        imagef_liberer(out);
        free(im);
        return NULL;
    }
    for (size_t i = 0; i < n; i++) {
        out->data[i] = spec->re[i];
        im[i] = spec->im[i];
    }
    if (!fft2d_coeur(out->data, im, w, h, +1)) {
        imagef_liberer(out);
        free(im);
        return NULL;
    }
    for (size_t i = 0; i < n; i++)
        out->data[i] /= (double)n;
    free(im);
    return out;
}

/* Decale circulairement un tableau w x h de (sx, sy) : l'element (x, y) va en ((x+sx) mod w, (y+sy) mod h). */
static int decaler(double *t, int w, int h, int sx, int sy)
{
    double *tmp = malloc((size_t)w * (size_t)h * sizeof *tmp);
    if (!tmp)
        return 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            tmp[(size_t)((y + sy) % h) * w + (x + sx) % w] = t[(size_t)y * w + x];
    for (size_t i = 0; i < (size_t)w * (size_t)h; i++)
        t[i] = tmp[i];
    free(tmp);
    return 1;
}

static TdiStatus decaler_spectre(ImageC *spec, int sx, int sy)
{
    if (!spec || !spec->re || !spec->im)
        return TDI_ERR_ARG;
    if (!decaler(spec->re, spec->largeur, spec->hauteur, sx, sy)
        || !decaler(spec->im, spec->largeur, spec->hauteur, sx, sy))
        return TDI_ERR_MEM;
    return TDI_OK;
}

TdiStatus fftshift(ImageC *spec)
{
    if (!spec)
        return TDI_ERR_ARG;
    return decaler_spectre(spec, spec->largeur / 2, spec->hauteur / 2);
}

TdiStatus ifftshift(ImageC *spec)
{
    if (!spec)
        return TDI_ERR_ARG;
    return decaler_spectre(spec, spec->largeur - spec->largeur / 2, spec->hauteur - spec->hauteur / 2);
}
