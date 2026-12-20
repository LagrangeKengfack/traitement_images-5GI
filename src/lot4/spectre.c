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
