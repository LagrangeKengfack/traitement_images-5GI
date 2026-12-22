/*
 * freeman.c : extraction du contour d'un objet binaire par code de Freeman.
 *
 * Lot 4 — chaîne de Freeman 8-connexe.
 *
 * Convention des 8 directions (origine en haut-gauche, x=colonne, y=ligne) :
 *   0 = E  (+x,  0)
 *   1 = NE (+x, -y)   ← y décroît vers le haut
 *   2 = N  ( 0, -y)
 *   3 = NO (-x, -y)
 *   4 = O  (-x,  0)
 *   5 = SO (-x, +y)
 *   6 = S  ( 0, +y)
 *   7 = SE (+x, +y)
 *
 * Algorithme : Moore Neighbor Tracing avec critère d'arrêt de Jacob.
 *   - p  : pixel courant sur le contour.
 *   - b  : dernier pixel de fond visité lors du tour autour de p (peut être
 *          hors image — traité comme fond).
 *   On tourne dans le sens horaire autour de p en partant de b
 *   jusqu'à trouver un pixel objet q. On passe à q, b devient le
 *   pixel de fond juste avant q dans la rotation.
 *
 *   Critère d'arrêt de Jacob :
 *     Après le premier pas (start → n2), on mémorise n2.
 *     On s'arrête quand on s'apprête à reproduire exactement le premier pas
 *     (p == start ET prochain pixel == n2).
 */

#include <stdlib.h>
#include "lot5.h"

/* Décalages pour les 8 directions Freeman */
static const int FDX[8] = {  1,  1,  0, -1, -1, -1,  0,  1 };
static const int FDY[8] = {  0, -1, -1, -1,  0,  1,  1,  1 };

/* Retourne 1 si (x,y) est dans l'image et est un pixel objet. */
static int est_objet(const Image *src, int x, int y)
{
    if (x < 0 || x >= src->largeur || y < 0 || y >= src->hauteur)
        return 0;
    return src->data[y * src->largeur + x] != 0;
}

/* Direction de p vers b parmi les 8 voisins.
 * Si b n'est pas un voisin direct (cas hors image), retourne la direction
 * la plus proche en tournant à partir de O (4). */
static int direction_vers(int px, int py, int bx, int by)
{
    for (int d = 0; d < 8; d++)
        if (px + FDX[d] == bx && py + FDY[d] == by)
            return d;
    /* b hors image : on calcule la direction approximée */
    int dx = bx - px, dy = by - py;
    for (int d = 0; d < 8; d++)
        if (FDX[d] == dx && FDY[d] == dy)
            return d;
    return 4; /* fallback : ouest */
}

/* -------------------------------------------------------------------------
 * freeman
 * ------------------------------------------------------------------------- */
TdiStatus freeman(const Image *src, int **code, int *longueur)
{
    if (!src || !code || !longueur)
        return TDI_ERR_ARG;
    if (src->canaux != 1)
        return TDI_ERR_ARG;

    int L = src->largeur;
    int H = src->hauteur;

    *code     = NULL;
    *longueur = 0;

    /* 1. Trouver le premier pixel objet. */
    int sx = -1, sy = -1;
    for (int y = 0; y < H && sx == -1; y++)
        for (int x = 0; x < L && sx == -1; x++)
            if (src->data[y * L + x] != 0) { sx = x; sy = y; }

    if (sx == -1)
        return TDI_OK; /* image sans objet */

    /* 2. Objet isolé (aucun voisin objet) → contour vide. */
    int a_voisin = 0;
    for (int d = 0; d < 8 && !a_voisin; d++)
        if (est_objet(src, sx + FDX[d], sy + FDY[d]))
            a_voisin = 1;
    if (!a_voisin)
        return TDI_OK;

    /* 3. Initialisation du suivi de Moore.
     *    b initial = pixel fictif à l'ouest de (sx,sy). */
    int px = sx, py = sy;
    int bx = sx - 1, by = sy;

    int capacite = 64;
    int *chaine  = malloc((size_t)capacite * sizeof *chaine);
    if (!chaine) return TDI_ERR_MEM;
    int taille = 0;

    /* Mémorise le second pixel (n2) pour le critère de Jacob. */
    int n2x = -1, n2y = -1;
    int premier_pas = 1;

    /* Borne de sécurité : le contour ne peut pas dépasser L*H*2 pas. */
    int limite = L * H * 2 + 8;

    for (int garde = 0; garde < limite; garde++) {
        /* Chercher le prochain pixel objet voisin de (px,py)
         * en tournant CW à partir de la direction (px→b). */
        int dir_b     = direction_vers(px, py, bx, by);
        int qx        = -1, qy = -1, dir_q = -1;
        int prev_bx   = bx, prev_by = by;

        for (int i = 1; i <= 8; i++) {
            int d  = (dir_b + i) % 8;
            int nx = px + FDX[d];
            int ny = py + FDY[d];

            if (!est_objet(src, nx, ny)) {
                prev_bx = nx;
                prev_by = ny;
                continue;
            }
            qx = nx; qy = ny; dir_q = d;
            break;
        }

        if (qx == -1) break; /* ne devrait pas arriver */

        /* Critère d'arrêt de Jacob :
         *   Après le premier pas, arrêter quand p == start ET next == n2. */
        if (!premier_pas && px == sx && py == sy && qx == n2x && qy == n2y)
            break;

        /* Enregistrer le code de direction. */
        if (taille == capacite) {
            capacite *= 2;
            int *tmp = realloc(chaine, (size_t)capacite * sizeof *chaine);
            if (!tmp) { free(chaine); return TDI_ERR_MEM; }
            chaine = tmp;
        }
        chaine[taille++] = dir_q;

        /* Mémoriser n2 après le premier pas. */
        if (premier_pas) {
            n2x = qx;
            n2y = qy;
            premier_pas = 0;
        }

        /* Avancer. */
        bx = prev_bx;
        by = prev_by;
        px = qx;
        py = qy;
    }

    *code     = chaine;
    *longueur = taille;
    return TDI_OK;
}
