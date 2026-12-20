#include <stdlib.h>
#include "lot4.h"

Image *element_structurant(ElemType type, int rayon)
{
    if (rayon < 0 || (type != ELEM_CROIX && type != ELEM_CARRE))
        return NULL;
    int t = 2 * rayon + 1;
    Image *e = image_creer(t, t, 1);
    if (!e)
        return NULL;
    for (int y = -rayon; y <= rayon; y++) {
        for (int x = -rayon; x <= rayon; x++) {
            int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
            int dans = (type == ELEM_CROIX) ? (ax + ay <= rayon) : 1;   /* D4 ou D8 <= rayon */
            if (dans)
                e->data[(size_t)(y + rayon) * t + (x + rayon)] = 255;
        }
    }
    return e;
}

/* Ramene une coordonnee hors de [0, n) a l'interieur selon le mode de bord ; -1 si le pixel vaut "fond" (BORD_ZERO). */
static int coord_bord(int c, int n, TdiBord bord)
{
    if (c >= 0 && c < n)
        return c;
    switch (bord) {
    case BORD_MIROIR: {
        if (n == 1)
            return 0;
        int periode = 2 * (n - 1);
        c %= periode;
        if (c < 0)
            c += periode;
        return c < n ? c : periode - c;
    }
    case BORD_REPLIQUE:
        return c < 0 ? 0 : n - 1;
    case BORD_ZERO:
    default:
        return -1;
    }
}

/* 1 si le pixel (x, y) est objet, en appliquant le mode de bord. */
static int est_objet(const Image *img, int x, int y, TdiBord bord)
{
    int cx = coord_bord(x, img->largeur, bord);
    int cy = coord_bord(y, img->hauteur, bord);
    if (cx < 0 || cy < 0)
        return 0;
    return img->data[(size_t)cy * img->largeur + cx] > 0;
}

static int args_valides(const Image *img, const Image *elem)
{
    return img && img->data && img->canaux == 1 && elem && elem->data && elem->canaux == 1
        && elem->largeur % 2 == 1 && elem->hauteur % 2 == 1;
}

/* Operation de base : mode_erosion = 1 -> erosion (tous), 0 -> dilatation (au moins un). */
static Image *operation_morpho(const Image *img, const Image *elem, TdiBord bord, int mode_erosion)
{
    if (!args_valides(img, elem))
        return NULL;
    Image *out = image_creer(img->largeur, img->hauteur, 1);
    if (!out)
        return NULL;
    int rx = elem->largeur / 2, ry = elem->hauteur / 2;
    for (int y = 0; y < img->hauteur; y++) {
        for (int x = 0; x < img->largeur; x++) {
            int tous = 1, un = 0;
            for (int j = 0; j < elem->hauteur && (tous || !mode_erosion); j++) {
                for (int i = 0; i < elem->largeur; i++) {
                    if (elem->data[(size_t)j * elem->largeur + i] == 0)
                        continue;
                    if (est_objet(img, x + i - rx, y + j - ry, bord)) {
                        un = 1;
                    } else {
                        tous = 0;
                    }
                }
            }
            if (mode_erosion ? tous : un)
                out->data[(size_t)y * img->largeur + x] = 255;
        }
    }
    return out;
}

Image *erosion(const Image *img, const Image *elem, TdiBord bord)
{
    return operation_morpho(img, elem, bord, 1);
}

Image *dilatation(const Image *img, const Image *elem, TdiBord bord)
{
    return operation_morpho(img, elem, bord, 0);
}

Image *ouverture(const Image *img, const Image *elem, TdiBord bord)
{
    Image *e = erosion(img, elem, bord);
    if (!e)
        return NULL;
    Image *d = dilatation(e, elem, bord);
    image_liberer(e);
    return d;
}

Image *fermeture(const Image *img, const Image *elem, TdiBord bord)
{
    Image *d = dilatation(img, elem, bord);
    if (!d)
        return NULL;
    Image *e = erosion(d, elem, bord);
    image_liberer(d);
    return e;
}

/* a "moins" b sur des images binaires : 255 ou a est objet et pas b. */
static Image *difference_binaire(const Image *a, const Image *b)
{
    Image *out = image_creer(a->largeur, a->hauteur, 1);
    if (!out)
        return NULL;
    size_t n = (size_t)a->largeur * (size_t)a->hauteur;
    for (size_t i = 0; i < n; i++)
        out->data[i] = (a->data[i] > 0 && b->data[i] == 0) ? 255 : 0;
    return out;
}

Image *gradient_interne(const Image *img, const Image *elem, TdiBord bord)
{
    Image *e = erosion(img, elem, bord);
    if (!e)
        return NULL;
    Image *out = difference_binaire(img, e);
    image_liberer(e);
    return out;
}

Image *gradient_externe(const Image *img, const Image *elem, TdiBord bord)
{
    Image *d = dilatation(img, elem, bord);
    if (!d)
        return NULL;
    Image *out = difference_binaire(d, img);
    image_liberer(d);
    return out;
}

Image *gradient_morphologique(const Image *img, const Image *elem, TdiBord bord)
{
    Image *d = dilatation(img, elem, bord);
    Image *e = erosion(img, elem, bord);
    Image *out = (d && e) ? difference_binaire(d, e) : NULL;
    image_liberer(d);
    image_liberer(e);
    return out;
}
