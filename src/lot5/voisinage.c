/*
 * voisinage.c : accesseurs de voisinage 4 et 8 pour une image.
 *
 * Lot 3 — utilitaires de voisinage.
 *
 * Convention : les pixels hors de l'image ne sont pas retournés.
 * Les tableaux xs[] et ys[] sont remplis dans l'ordre standard et
 * *nb reçoit le nombre de voisins valides effectivement écrits.
 *
 * Ordre 4-voisinage  : E(+x), O(-x), S(+y), N(-y).
 * Ordre 8-voisinage  : E, NE, N, NO, O, SO, S, SE
 *                      (sens anti-horaire depuis l'est, convention Freeman).
 */

#include "lot5.h"

/* -------------------------------------------------------------------------
 * voisins_4 — 4-voisinage
 * ------------------------------------------------------------------------- */
void voisins_4(int x, int y, int largeur, int hauteur,
               int xs[], int ys[], int *nb)
{
    static const int dx[4] = {  1, -1,  0,  0 };
    static const int dy[4] = {  0,  0,  1, -1 };

    *nb = 0;
    for (int d = 0; d < 4; d++) {
        int nx = x + dx[d];
        int ny = y + dy[d];
        if (nx >= 0 && nx < largeur && ny >= 0 && ny < hauteur) {
            xs[*nb] = nx;
            ys[*nb] = ny;
            (*nb)++;
        }
    }
}

/* -------------------------------------------------------------------------
 * voisins_8 — 8-voisinage
 * Ordre des 8 directions (convention Freeman 8-connexité) :
 *   0=E, 1=NE, 2=N, 3=NO, 4=O, 5=SO, 6=S, 7=SE
 * ------------------------------------------------------------------------- */
void voisins_8(int x, int y, int largeur, int hauteur,
               int xs[], int ys[], int *nb)
{
    /* dx/dy dans l'ordre Freeman : E, NE, N, NO, O, SO, S, SE */
    static const int dx[8] = {  1,  1,  0, -1, -1, -1,  0,  1 };
    static const int dy[8] = {  0, -1, -1, -1,  0,  1,  1,  1 };

    *nb = 0;
    for (int d = 0; d < 8; d++) {
        int nx = x + dx[d];
        int ny = y + dy[d];
        if (nx >= 0 && nx < largeur && ny >= 0 && ny < hauteur) {
            xs[*nb] = nx;
            ys[*nb] = ny;
            (*nb)++;
        }
    }
}
