/* Order of the players by their scores */
#include "object.h"

void free_sfx(struct Object *obj)
{
}

/* Sorts the scores from high to low; order gets the numbers of the players */
void sort_scores_order(s32 *scores, s32 *order)
{
    s32 i, count, last, sorted;

    for (i = 0; i < gGameSetup.racerCount; i++)
        order[i] = i;
    count = gGameSetup.racerCount;
    do {
        last = count - 1;
        sorted = 1;
        for (i = 0; last > i; i++) {
            if (scores[i] < scores[i + 1]) {
                s32 t = scores[i];

                scores[i] = scores[i + 1];
                scores[i + 1] = t;
                t = order[i];
                order[i] = order[i + 1];
                order[i + 1] = t;
                sorted = 0;
            }
        }
        count = last;
    } while (!sorted);
}
