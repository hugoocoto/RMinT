/* Self-check for rmint.h and rmint_multitype.h.
   cc -std=c99 -Wall -Wextra -fsanitize=address,undefined test.c multi.c other.c -lm
   ASAN_OPTIONS=allocator_may_return_null=1 ./a.out */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define RMINT_IMPLEMENTATION
#include "../rmint.h" /* default: float, name rmint */

int other_tu_poll_count(void); /* other.c: rmint.h without IMPLEMENTATION */
void multitype_test(void);     /* multi.c: rmint_multitype.h, two types */

int main(void)
{
        float f;
        struct rmint_struct_rmint t;

        /* 1: poll on empty */
        assert(rmint_create(&t, 3) == 0);
        assert(rmint_poll(&t, &f) == -1);
        /* top-3 of a sequence, ascending poll */
        float in[] = { 5, 1, 9, 3, 7, 2, 8 };
        for (int i = 0; i < 7; i++) rmint_add(&t, in[i]);
        assert(rmint_poll(&t, &f) == 0 && f == 7);
        assert(rmint_poll(&t, &f) == 0 && f == 8);
        assert(rmint_poll(&t, &f) == 0 && f == 9);
        assert(rmint_poll(&t, &f) == -1);
        rmint_destroy(&t);
        /* safe after destroy */
        rmint_add(&t, 1);
        assert(rmint_poll(&t, &f) == -1);

        /* 2: capacity 0 */
        assert(rmint_create(&t, 0) == 0);
        rmint_add(&t, 42);
        assert(rmint_poll(&t, &f) == -1);
        rmint_destroy(&t);

        /* 3: bad capacity and allocation failure */
        assert(rmint_create(&t, -1) == -1 && t.items == NULL);
        assert(rmint_create(&t, (long) (((size_t) -1) / 2)) == -1 && t.items == NULL);

        /* 5: NaN never displaces real values with the default LESS */
        assert(rmint_create(&t, 2) == 0);
        rmint_add(&t, 1);
        rmint_add(&t, NAN);
        rmint_add(&t, 3);
        rmint_add(&t, 2);
        rmint_add(&t, NAN);
        assert(rmint_poll(&t, &f) == 0 && f == 2);
        assert(rmint_poll(&t, &f) == 0 && f == 3);
        rmint_destroy(&t);

        multitype_test();
        assert(other_tu_poll_count() == 2);
        puts("ok");
        return 0;
}
