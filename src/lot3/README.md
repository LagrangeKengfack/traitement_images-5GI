# Lot 3 : convolution, lissage, rehaussement, contours et Canny

Membre : TCHOYI Abraham Wilson (22P506). Branche : `m3/abraham`. 24 fonctions, déclarées dans `include/lot3.h`.

## Compilation et tests

Depuis la racine du dépôt :

```
make            # compile tout le code de src/
make test       # compile et lance tous les tests, dont ceux du lot 3
```

Pour lancer un seul test du lot après `make test` :

```
./build/tests/lot3/test_canny
```

Dans CLion, ouvrir le dossier du dépôt : chaque fichier `tests/lot3/test_*.c` devient une cible exécutable (`lot3_test_canny`, etc.).

Le lot n'utilise que la bibliothèque standard C et `libm`. Il ne dépend d'aucun autre lot : les 8 voisins d'un pixel, utiles à l'hystérésis et à la fermeture des contours, sont codés localement dans `src/lot3/lot3_interne.h`.

## Fichiers et fonctions

| Fichier | Fonctions | Cours |
|---|---|---|
| `convolution.c` | `pad`, `convolution2d`, `convolution_partielle` | C3 d.4-14 |
| `lissage.c` | `noyau_moyenneur`, `filtre_moyenneur`, `noyau_gaussien`, `filtre_gaussien` | C3 d.16-20 |
| `rehaussement.c` | `filtre_passe_haut`, `accentuation_unsharp` | C3 d.15, C4 d.26-31 |
| `gradient.c` | `derivee_simple`, `roberts`, `prewitt`, `sobel`, `isotropique`, `norme_gradient`, `direction_gradient`, `seuiller_gradient` | C5 d.10-19 |
| `laplacien.c` | `laplacien`, `passages_par_zero` | C5 d.21-26 |
| `canny.c` | `suppression_non_maxima`, `seuillage_hysteresis`, `canny` | C5 d.35, 41 ; C7 d.23-27 |
| `contours.c` | `extremites`, `fermer_contours` | C7 d.24-26 |

Chaque fichier a son test dans `tests/lot3/test_<fichier>.c`.

## Conventions du lot

Les filtres prennent une image en niveaux de gris (`Image` à 1 canal) et refusent une image RVB. Seul `pad` accepte aussi 3 canaux, car le lot 2 s'en sert pour ses filtres d'ordre.

Un noyau est une `ImageF` : le coefficient (i, j) est dans `data[j * largeur + i]` et l'origine du noyau est en `((largeur - 1) / 2, (hauteur - 1) / 2)`, c'est-à-dire au centre pour une taille impaire.

`convolution2d` applique la formule du cours, I'(i, j) = somme I(i - u, j - v) . filtre(u, v), puis divise par la somme des coefficients. Quand cette somme est nulle (masques de dérivée, laplacien, passe-haut), il n'y a pas de division.

Les masques de gradient sont appliqués tels qu'ils sont écrits dans le cours. Le code les retourne avant d'appeler `convolution2d`, pour que Gx soit positif quand l'intensité augmente vers la droite, et Gy positif quand elle augmente vers le bas. Les masques 2 x 2 (Roberts, [-1 1]) sont placés dans un 3 x 3 pour avoir un centre.

Les résultats signés (gradient, laplacien, passe-haut) sont des `ImageF`. Les images lissées ou rehaussées sont des `Image`, arrondies et écrêtées à [0, 255]. Les images de contours valent 0 ou 255.

## Compléments au cours

Trois fonctions sont seulement citées dans le cours (type I). Elles sont complétées d'après Gonzalez & Woods, *Digital Image Processing* :

- `noyau_gaussien` calcule g(x, y) = exp(-(x² + y²) / 2σ²), normalisé à une somme de 1. Avec σ = 1,4, le 5 x 5 obtenu est à moins d'une unité près le noyau entier du cours (1/98 . [1 2 3 2 1 ; 2 6 8 6 2 ; ...]).
- `isotropique` reprend Sobel avec un poids central de √2 au lieu de 2.
- `canny` enchaîne le lissage gaussien (taille 2 ⌈3σ⌉ + 1), Sobel, la suppression des non-maxima et l'hystérésis, avec des bords en miroir.

`filtre_passe_haut` utilise le masque [-1 -1 -1 ; -1 8 -1 ; -1 -1 -1], de somme nulle. `accentuation_unsharp` ajoute ce résultat à l'image originale, ce qui revient au masque de rehaussement [-1 -1 -1 ; -1 9 -1 ; -1 -1 -1].

## Exemples d'entrée et de sortie

Tous ces exemples sont vérifiés par les tests.

`pad` sur la ligne [1 2 3] avec une marge de 2 :

```
BORD_ZERO      0 0 1 2 3 0 0
BORD_REPLIQUE  1 1 1 2 3 3 3
BORD_MIROIR    3 2 1 2 3 2 1
```

`convolution2d` d'une impulsion [0 0 6 0 0] par le noyau [1 2 3] (somme 6) donne [0 1 2 3 0] : la convolution d'une impulsion reproduit le noyau.

`sobel` sur une image dont chaque ligne vaut [10 10 10 50 50 50] donne pour Gx [0 0 160 160 0 0] et un Gy nul. `seuiller_gradient` avec S = 100 garde les deux colonnes du milieu.

`laplacien` (4 voisins) sur [10 10 50 50] donne [0 40 -40 0] ; `passages_par_zero` marque le seul pixel x = 1.

`seuillage_hysteresis` sur [0 5 12 5 3 5 0], seuils 4 et 10, donne [0 255 255 255 0 0 0] : le dernier 5 n'est relié à aucun pixel fort.

`fermer_contours` sur la ligne `###...###` (trou de 3 pixels, norme du gradient forte sur la ligne) donne `#########` avec `longueur_max = 3`, et laisse la ligne inchangée avec `longueur_max = 2`.

`canny(img, 1.0, 50, 150)` sur un carré clair (o) de 6 x 6 pixels posé sur un fond sombre (.) :

```
.....######.....
.....#oooo#.....
.....#oooo#.....
.....#oooo#.....
.....#oooo#.....
.....######.....
```

Le contour est fermé, fait 1 pixel d'épaisseur et suit le bord du carré.
