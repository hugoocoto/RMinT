#include <assert.h>
#include <stdlib.h>

struct hit { long id; float score; };

#define RMINT_TYPE struct hit
#define RMINT_LESS(a, b) ((a).score < (b).score)
#define RMINT_NAME tophit
#define RMINT_IMPLEMENTATION
#include "../rmint_multitype.h"

#define RMINT_TYPE int
#define RMINT_NAME topi
#define RMINT_IMPLEMENTATION
#include "../rmint_multitype.h"

static int cmp_desc(const void *a, const void *b)
{
        int x = *(const int *) a, y = *(const int *) b;
        return (x < y) - (x > y);
}

void multitype_test(void)
{
        /* struct type */
        struct rmint_struct_tophit h;
        struct hit out;
        assert(tophit_create(&h, 2) == 0);
        for (long i = 0; i < 5; i++) tophit_add(&h, (struct hit) { i, (float) ((i * 3) % 5) });
        /* scores: 0,3,1,4,2 -> top2 = 3 (id1), 4 (id3) */
        assert(tophit_poll(&h, &out) == 0 && out.id == 1);
        assert(tophit_poll(&h, &out) == 0 && out.id == 3);
        tophit_destroy(&h);

        /* random: compare against qsort for several K */
        srand(1);
        enum { N = 10000 };
        static int x[N], s[N];
        for (int i = 0; i < N; i++) s[i] = x[i] = rand() % 1000;
        qsort(s, N, sizeof(int), cmp_desc);
        long ks[] = { 1, 2, 7, 100, N - 1, N, N + 5 };
        for (int k = 0; k < 7; k++) {
                struct rmint_struct_topi ti;
                int v;
                long K = ks[k], kept = K < N ? K : N;
                assert(topi_create(&ti, K) == 0);
                for (int i = 0; i < N; i++) topi_add(&ti, x[i]);
                for (long j = kept - 1; j >= 0; j--) assert(topi_poll(&ti, &v) == 0 && v == s[j]);
                assert(topi_poll(&ti, &v) == -1);
                topi_destroy(&ti);
        }

}
