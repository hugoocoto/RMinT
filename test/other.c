#include "../rmint.h"
int other_tu_poll_count(void)
{
        struct rmint_struct_rmint t;
        float f;
        int n = 0;
        if (rmint_create(&t, 2) != 0) return -1;
        rmint_add(&t, 1); rmint_add(&t, 2); rmint_add(&t, 3);
        while (rmint_poll(&t, &f) == 0) n++;
        rmint_destroy(&t);
        return n;
}
