#include <math.h>
#include <stdlib.h>
#include "lot4.h"

ImageF *module(const ImageC *spec)
{
    if (!spec || !spec->re || !spec->im)
        return NULL;
    ImageF *out = imagef_creer(spec->largeur, spec->hauteur);
    if (!out)
        return NULL;
    size_t n = (size_t)spec->largeur * (size_t)spec->hauteur;
    for (size_t i = 0; i < n; i++)
        out->data[i] = hypot(spec->re[i], spec->im[i]);
    return out;
}

ImageF *phase(const ImageC *spec)
{
    if (!spec || !spec->re || !spec->im)
        return NULL;
    ImageF *out = imagef_creer(spec->largeur, spec->hauteur);
    if (!out)
        return NULL;
    size_t n = (size_t)spec->largeur * (size_t)spec->hauteur;
    for (size_t i = 0; i < n; i++)
        out->data[i] = atan2(spec->im[i], spec->re[i]);
    return out;
}

ImageF *spectre_log(const ImageC *spec)
{
    if (!spec || !spec->re || !spec->im)
        return NULL;
    ImageF *out = imagef_creer(spec->largeur, spec->hauteur);
    if (!out)
        return NULL;
    size_t n = (size_t)spec->largeur * (size_t)spec->hauteur;
    for (size_t i = 0; i < n; i++)
        out->data[i] = log(1.0 + hypot(spec->re[i], spec->im[i]));
    return out;
}

TdiStatus energie_par_rayon(const ImageC *spec, double *profil, int nb)
{
    if (!spec || !spec->re || !spec->im || !profil || nb <= 0)
        return TDI_ERR_ARG;
    double *tranche = calloc((size_t)nb, sizeof *tranche);   /* energie des pixels a distance dans ]r-1, r] */
    if (!tranche)
        return TDI_ERR_MEM;
    int w = spec->largeur, h = spec->hauteur;
    int cx = w / 2, cy = h / 2;
    double total = 0.0;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t i = (size_t)y * w + x;
            double e = spec->re[i] * spec->re[i] + spec->im[i] * spec->im[i];
            double d = hypot((double)(x - cx), (double)(y - cy));
            int r = (int)ceil(d - 1e-12);        /* plus petit rayon entier dont le disque contient ce pixel */
            total += e;
            if (r < nb)
                tranche[r] += e;
        }
    }
    double cumul = 0.0;
    for (int r = 0; r < nb; r++) {
        cumul += tranche[r];
        profil[r] = total > 0.0 ? cumul / total : 0.0;
    }
    free(tranche);
    return TDI_OK;
}
