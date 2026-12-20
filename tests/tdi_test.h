/* Mini-outil de test commun (aucune dépendance externe). */
#ifndef TDI_TEST_H
#define TDI_TEST_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int tdi_echecs = 0;
static int tdi_total  = 0;

#define CHECK(cond) do { \
    tdi_total++; \
    if (!(cond)) { \
        tdi_echecs++; \
        fprintf(stderr, "ECHEC %s:%d : %s\n", __FILE__, __LINE__, #cond); \
    } \
} while (0)

#define CHECK_NEAR(a, b, eps) CHECK(fabs((double)(a) - (double)(b)) <= (eps))

/* À appeler en dernière ligne de main() : return TDI_BILAN(); */
#define TDI_BILAN() (printf("%d/%d verifications reussies\n", tdi_total - tdi_echecs, tdi_total), \
                     tdi_echecs ? EXIT_FAILURE : EXIT_SUCCESS)

#endif /* TDI_TEST_H */
