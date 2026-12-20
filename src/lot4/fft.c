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
