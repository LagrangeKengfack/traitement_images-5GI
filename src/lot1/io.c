/*
 * io.c : lecture et ecriture des images PGM / PPM (cours, formats sans compression).
 *
 * Un fichier PGM/PPM commence par :
 *   - un "nombre magique" : P2/P5 pour le gris, P3/P6 pour la couleur ;
 *   - la largeur, la hauteur, puis la valeur maximale (souvent 255) ;
 *   - les pixels, soit en nombres texte (P2, P3), soit en octets (P5, P6).
 * Les lignes qui commencent par '#' sont des commentaires : on les ignore.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lot1.h"

/* Passe les espaces et les commentaires pour arriver au prochain nombre utile. */
static int passer_blancs_et_commentaires(FILE *f)
{
    int c;

    for (;;) {
        c = fgetc(f);
        if (c == EOF)
            return 0;

        /* Un commentaire va jusqu'a la fin de la ligne. */
        if (c == '#') {
            while ((c = fgetc(f)) != EOF && c != '\n')
                ;
            continue;
        }

        if (!isspace(c)) {
            ungetc(c, f);
            return 1;
        }
    }
}

/* Lit un entier dans l'en-tete (largeur, hauteur ou maximum). */
static int lire_entier_entete(FILE *f, int *valeur)
{
    if (!passer_blancs_et_commentaires(f))
        return 0;
    return fscanf(f, "%d", valeur) == 1;
}

/*
 * Lit l'en-tete commun : magique attendu (ex. "P5"), dimensions et maximum.
 * Renvoie 1 si tout est correct, 0 sinon.
 */
static int lire_entete(FILE *f, char magique[3], int *largeur, int *hauteur, int *maximum)
{
    if (!passer_blancs_et_commentaires(f))
        return 0;
    if (fscanf(f, "%2s", magique) != 1)
        return 0;
    if (!lire_entier_entete(f, largeur) || !lire_entier_entete(f, hauteur) ||
        !lire_entier_entete(f, maximum))
        return 0;
    if (*largeur <= 0 || *hauteur <= 0 || *maximum <= 0 || *maximum > 255)
        return 0;
    return 1;
}

/* Convertit une valeur lue (0..maximum) vers l'intervalle 0..255 du type Image. */
static uint8_t vers_octet(int valeur, int maximum)
{
    if (valeur < 0)
        valeur = 0;
    if (valeur > maximum)
        valeur = maximum;
    if (maximum == 255)
        return (uint8_t)valeur;
    /* Arrondi au plus proche pour ne pas perdre trop d'information. */
    return (uint8_t)((valeur * 255 + maximum / 2) / maximum);
}

Image *lire_pgm(const char *chemin)
{
    FILE *f;
    char magique[3];
    int largeur, hauteur, maximum;
    Image *img;
    int n, i;

    if (!chemin)
        return NULL;

    f = fopen(chemin, "rb");
    if (!f)
        return NULL;

    if (!lire_entete(f, magique, &largeur, &hauteur, &maximum)) {
        fclose(f);
        return NULL;
    }

    /* P2 = gris texte, P5 = gris binaire. Tout autre format est refuse. */
    if (!(magique[0] == 'P' && (magique[1] == '2' || magique[1] == '5') && magique[2] == '\0')) {
        fclose(f);
        return NULL;
    }

    img = image_creer(largeur, hauteur, 1);
    if (!img) {
        fclose(f);
        return NULL;
    }

    n = largeur * hauteur;

    if (magique[1] == '5') {
        /* Apres le maximum, un seul caractere blanc separe l'en-tete des octets. */
        int c = fgetc(f);
        if (c == EOF || !isspace(c)) {
            image_liberer(img);
            fclose(f);
            return NULL;
        }
        if ((int)fread(img->data, 1, (size_t)n, f) != n) {
            image_liberer(img);
            fclose(f);
            return NULL;
        }
        if (maximum != 255) {
            for (i = 0; i < n; i++)
                img->data[i] = vers_octet(img->data[i], maximum);
        }
    } else {
        /* P2 : chaque pixel est un entier ecrit en texte. */
        for (i = 0; i < n; i++) {
            int v;
            if (!passer_blancs_et_commentaires(f) || fscanf(f, "%d", &v) != 1) {
                image_liberer(img);
                fclose(f);
                return NULL;
            }
            img->data[i] = vers_octet(v, maximum);
        }
    }

    fclose(f);
    return img;
}

TdiStatus ecrire_pgm(const char *chemin, const Image *img)
{
    FILE *f;
    int n;

    if (!chemin || !img || !img->data)
        return TDI_ERR_ARG;
    if (img->canaux != 1)
        return TDI_ERR_ARG;
    if (img->largeur <= 0 || img->hauteur <= 0)
        return TDI_ERR_DIM;

    f = fopen(chemin, "wb");
    if (!f)
        return TDI_ERR_IO;

    /* En-tete P5 : format binaire, dimensions, maximum 255. */
    if (fprintf(f, "P5\n%d %d\n255\n", img->largeur, img->hauteur) < 0) {
        fclose(f);
        return TDI_ERR_IO;
    }

    n = img->largeur * img->hauteur;
    if ((int)fwrite(img->data, 1, (size_t)n, f) != n) {
        fclose(f);
        return TDI_ERR_IO;
    }

    fclose(f);
    return TDI_OK;
}

Image *lire_ppm(const char *chemin)
{
    FILE *f;
    char magique[3];
    int largeur, hauteur, maximum;
    Image *img;
    int n, i;

    if (!chemin)
        return NULL;

    f = fopen(chemin, "rb");
    if (!f)
        return NULL;

    if (!lire_entete(f, magique, &largeur, &hauteur, &maximum)) {
        fclose(f);
        return NULL;
    }

    /* P3 = couleur texte, P6 = couleur binaire. */
    if (!(magique[0] == 'P' && (magique[1] == '3' || magique[1] == '6') && magique[2] == '\0')) {
        fclose(f);
        return NULL;
    }

    img = image_creer(largeur, hauteur, 3);
    if (!img) {
        fclose(f);
        return NULL;
    }

    n = largeur * hauteur * 3;

    if (magique[1] == '6') {
        int c = fgetc(f);
        if (c == EOF || !isspace(c)) {
            image_liberer(img);
            fclose(f);
            return NULL;
        }
        if ((int)fread(img->data, 1, (size_t)n, f) != n) {
            image_liberer(img);
            fclose(f);
            return NULL;
        }
        if (maximum != 255) {
            for (i = 0; i < n; i++)
                img->data[i] = vers_octet(img->data[i], maximum);
        }
    } else {
        for (i = 0; i < n; i++) {
            int v;
            if (!passer_blancs_et_commentaires(f) || fscanf(f, "%d", &v) != 1) {
                image_liberer(img);
                fclose(f);
                return NULL;
            }
            img->data[i] = vers_octet(v, maximum);
        }
    }

    fclose(f);
    return img;
}

TdiStatus ecrire_ppm(const char *chemin, const Image *img)
{
    FILE *f;
    int n;

    if (!chemin || !img || !img->data)
        return TDI_ERR_ARG;
    if (img->canaux != 3)
        return TDI_ERR_ARG;
    if (img->largeur <= 0 || img->hauteur <= 0)
        return TDI_ERR_DIM;

    f = fopen(chemin, "wb");
    if (!f)
        return TDI_ERR_IO;

    if (fprintf(f, "P6\n%d %d\n255\n", img->largeur, img->hauteur) < 0) {
        fclose(f);
        return TDI_ERR_IO;
    }

    n = img->largeur * img->hauteur * 3;
    if ((int)fwrite(img->data, 1, (size_t)n, f) != n) {
        fclose(f);
        return TDI_ERR_IO;
    }

    fclose(f);
    return TDI_OK;
}

/* Vrai si le chemin se termine par l'extension donnee (ex. ".pgm"), sans tenir compte de la casse. */
static int extension_egale(const char *chemin, const char *ext)
{
    size_t nchemin = strlen(chemin);
    size_t next = strlen(ext);
    size_t i;

    if (nchemin < next)
        return 0;
    for (i = 0; i < next; i++) {
        unsigned char a = (unsigned char)chemin[nchemin - next + i];
        unsigned char b = (unsigned char)ext[i];
        if (tolower(a) != tolower(b))
            return 0;
    }
    return 1;
}

Image *lire_image(const char *chemin)
{
    if (!chemin)
        return NULL;
    if (extension_egale(chemin, ".pgm"))
        return lire_pgm(chemin);
    if (extension_egale(chemin, ".ppm"))
        return lire_ppm(chemin);
    return NULL;
}

TdiStatus ecrire_image(const char *chemin, const Image *img)
{
    if (!chemin || !img)
        return TDI_ERR_ARG;
    if (extension_egale(chemin, ".pgm"))
        return ecrire_pgm(chemin, img);
    if (extension_egale(chemin, ".ppm"))
        return ecrire_ppm(chemin, img);
    return TDI_ERR_ARG;
}
