/*
 * histogrammes.c : implémentation des opérations d'histogramme du lot 2
 * (chapitre 2 du cours de traitement d'images).
 */
#include "lot2.h"

/* Vérifie la validité structurelle d'une image (dimensions et canaux). */
static int image_valide(const Image *img)
{
    return img != NULL &&
           img->data != NULL &&
           img->largeur > 0 &&
           img->hauteur > 0 &&
           (img->canaux == 1 || img->canaux == 3);
}

/* Arrondit un flottant à l'entier le plus proche puis l'écrête dans [0, 255]. */
static uint8_t clamp_arrondi_u8(double val)
{
    if (val <= 0.0)
        return 0;
    if (val >= 255.0)
        return 255;
    return (uint8_t)(val + 0.5);
}

/* Ramène un indice hors bornes par réflexion miroir f(-x) = f(x). */
static int indice_miroir(int idx, int dim)
{
    if (dim <= 1)
        return 0;
    while (idx < 0 || idx >= dim) {
        if (idx < 0)
            idx = -idx;
        else
            idx = 2 * (dim - 1) - idx;
    }
    return idx;
}

/* Lit le pixel (x, y, c) en appliquant la politique de bord demandée. */
static uint8_t lire_pixel_bord(const Image *img, int x, int y, int c, TdiBord bord)
{
    int w = img->largeur;
    int h = img->hauteur;

    if (bord == BORD_ZERO) {
        if (x < 0 || x >= w || y < 0 || y >= h)
            return 0;
    } else if (bord == BORD_REPLIQUE) {
        if (x < 0)
            x = 0;
        else if (x >= w)
            x = w - 1;
        if (y < 0)
            y = 0;
        else if (y >= h)
            y = h - 1;
    } else {
        x = indice_miroir(x, w);
        y = indice_miroir(y, h);
    }

    size_t pos = ((size_t)y * (size_t)w + (size_t)x) * (size_t)img->canaux + (size_t)c;
    return img->data[pos];
}

TdiStatus histogramme(const Image *img, int canal, size_t hist[TDI_NIVEAUX_GRIS])
{
    if (!img || !img->data || !hist)
        return TDI_ERR_ARG;
    if (img->largeur <= 0 || img->hauteur <= 0 || (img->canaux != 1 && img->canaux != 3))
        return TDI_ERR_DIM;
    if (canal < 0 || canal >= img->canaux)
        return TDI_ERR_ARG;

    for (int k = 0; k < TDI_NIVEAUX_GRIS; k++)
        hist[k] = 0;

    size_t nb_pixels = (size_t)img->largeur * (size_t)img->hauteur;
    size_t pas = (size_t)img->canaux;
    for (size_t i = 0; i < nb_pixels; i++) {
        uint8_t val = img->data[i * pas + (size_t)canal];
        hist[val]++;
    }

    return TDI_OK;
}

TdiStatus histogramme_normalise(const size_t hist[TDI_NIVEAUX_GRIS],
                                size_t nb_pixels,
                                double hist_n[TDI_NIVEAUX_GRIS])
{
    if (!hist || !hist_n || nb_pixels == 0)
        return TDI_ERR_ARG;

    double n = (double)nb_pixels;
    for (int i = 0; i < TDI_NIVEAUX_GRIS; i++)
        hist_n[i] = (double)hist[i] / n;

    return TDI_OK;
}

TdiStatus histogramme_cumule(const double hist_n[TDI_NIVEAUX_GRIS],
                             double hist_c[TDI_NIVEAUX_GRIS])
{
    if (!hist_n || !hist_c)
        return TDI_ERR_ARG;

    double somme = 0.0;
    for (int i = 0; i < TDI_NIVEAUX_GRIS; i++) {
        somme += hist_n[i];
        hist_c[i] = somme;
    }

    return TDI_OK;
}

Image *egalisation(const Image *img)
{
    if (!image_valide(img))
        return NULL;

    Image *out = image_creer(img->largeur, img->hauteur, img->canaux);
    if (!out)
        return NULL;

    size_t nb_pixels = (size_t)img->largeur * (size_t)img->hauteur;
    size_t pas = (size_t)img->canaux;

    for (int c = 0; c < img->canaux; c++) {
        size_t hist[TDI_NIVEAUX_GRIS];
        double hist_n[TDI_NIVEAUX_GRIS];
        double hist_c[TDI_NIVEAUX_GRIS];
        uint8_t lut[TDI_NIVEAUX_GRIS];

        if (histogramme(img, c, hist) != TDI_OK ||
            histogramme_normalise(hist, nb_pixels, hist_n) != TDI_OK ||
            histogramme_cumule(hist_n, hist_c) != TDI_OK) {
            image_liberer(out);
            return NULL;
        }

        for (int k = 0; k < TDI_NIVEAUX_GRIS; k++)
            lut[k] = clamp_arrondi_u8(hist_c[k] * 255.0);

        for (size_t i = 0; i < nb_pixels; i++) {
            size_t pos = i * pas + (size_t)c;
            out->data[pos] = lut[img->data[pos]];
        }
    }

    return out;
}

Image *egalisation_locale(const Image *img, int taille_fenetre, TdiBord bord)
{
    if (!image_valide(img))
        return NULL;
    if (taille_fenetre <= 0 || (taille_fenetre % 2) == 0)
        return NULL;
    if (bord != BORD_ZERO && bord != BORD_MIROIR && bord != BORD_REPLIQUE)
        return NULL;

    Image *out = image_creer(img->largeur, img->hauteur, img->canaux);
    if (!out)
        return NULL;

    int w = img->largeur;
    int h = img->hauteur;
    int rayon = taille_fenetre / 2;
    size_t nb_voisins = (size_t)taille_fenetre * (size_t)taille_fenetre;
    size_t pas = (size_t)img->canaux;

    for (int c = 0; c < img->canaux; c++) {
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                size_t pos = ((size_t)y * (size_t)w + (size_t)x) * pas + (size_t)c;
                uint8_t centre = img->data[pos];

                /*
                 * C_local(centre) = somme_{j <= centre} h_local(j) / nb_voisins,
                 * ce qui équivaut à compter les pixels de la fenêtre <= centre.
                 */
                size_t nb_inf_egal = 0;
                for (int dy = -rayon; dy <= rayon; dy++) {
                    for (int dx = -rayon; dx <= rayon; dx++) {
                        uint8_t v = lire_pixel_bord(img, x + dx, y + dy, c, bord);
                        if (v <= centre)
                            nb_inf_egal++;
                    }
                }

                double cdf = (double)nb_inf_egal / (double)nb_voisins;
                out->data[pos] = clamp_arrondi_u8(cdf * 255.0);
            }
        }
    }

    return out;
}
