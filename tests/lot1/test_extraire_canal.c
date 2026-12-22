#include "lot1.h"
#include "tdi_test.h"

int main(void)
{
    Image *src = image_creer(2, 1, 3);
    Image *canal;

    CHECK(src != NULL);
    src->data[0] = 10; src->data[1] = 20; src->data[2] = 30;
    src->data[3] = 40; src->data[4] = 50; src->data[5] = 60;

    canal = extraire_canal(src, 'R');
    CHECK(canal != NULL && canal->data[0] == 10 && canal->data[1] == 40);
    image_liberer(canal);

    canal = extraire_canal(src, 'g');
    CHECK(canal != NULL && canal->data[0] == 20 && canal->data[1] == 50);
    image_liberer(canal);

    canal = extraire_canal(src, 'B');
    CHECK(canal != NULL && canal->data[0] == 30 && canal->data[1] == 60);
    image_liberer(canal);

    CHECK(extraire_canal(src, 'X') == NULL);
    CHECK(extraire_canal(NULL, 'R') == NULL);

    image_liberer(src);
    return TDI_BILAN();
}
