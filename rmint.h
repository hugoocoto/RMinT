/* rmint.h - v1.0 - public domain rolling min tree (top-K) - Hugo Coto Florez 2026

   To use this library, do this in *one* C file:
      #define RMINT_IMPLEMENTATION
      #include "rmint.h"

   In other source files, just include the header normally:
      #include "rmint.h"

   This header can be included multiple times, once per element type. Each
   include reads RMINT_TYPE, RMINT_LESS, RMINT_NAME and RMINT_IMPLEMENTATION
   and #undefs them at the end, so every include sets its own values.

   For multiple types, include it once per type with a distinct RMINT_NAME:
      #define RMINT_TYPE double
      #define RMINT_NAME topd
      #define RMINT_IMPLEMENTATION
      #include "rmint.h"

   In other source files, include it with the same RMINT_TYPE, RMINT_LESS
   and RMINT_NAME but without RMINT_IMPLEMENTATION (e.g. via a small wrapper
   header of your own with an include guard).

TABLE OF CONTENTS

  Table of Contents
  License
  Documentation
  Notes
  Credits

LICENSE

  Placed in the public domain and also MIT licensed.
  See end of file for detailed license information.

DOCUMENTATION

  A Rolling Min Tree keeps the K largest elements seen so far in a
  fixed-capacity min-heap of size K. Adding costs O(log K), memory is O(K).

  Configuration (define before each include; all are #undef'd after it):

    RMINT_TYPE        Element type. Default: float. Structs are allowed.
    RMINT_LESS(a, b)  Strict "a < b" for two RMINT_TYPE values.
                      Default: ((a) < (b)), with NaN treated as the smallest
                      value so NaNs never displace real values.
                      Required for structs, e.g.
                        #define RMINT_LESS(a, b) ((a).score < (b).score)
    RMINT_NAME        Name used for the API. Default: rmint.
                      Must differ per type in the same program.
                      Produces 'struct rmint_struct_<NAME>' and the
                      functions <NAME>_create, <NAME>_add, <NAME>_poll and
                      <NAME>_destroy.

  Example:
    struct hit { long id; float score; };

    #define RMINT_TYPE struct hit
    #define RMINT_LESS(a, b) ((a).score < (b).score)
    #define RMINT_NAME tophit
    #define RMINT_IMPLEMENTATION
    #include "rmint.h"

    #define RMINT_TYPE double
    #define RMINT_NAME top
    #define RMINT_IMPLEMENTATION
    #include "rmint.h"

    struct rmint_struct_top t;
    double v;
    if (top_create(&t, 10) != 0) abort();
    for (long i = 0; i < n; i++) top_add(&t, x[i]);
    while (top_poll(&t, &v) == 0) printf("%f\n", v); // ascending order
    top_destroy(&t);

  Functions (shown with the default name 'rmint'):

    rmint_create
      Allocates a tree that keeps the 'capacity' largest elements.
      Capacity 0 is valid (the tree ignores every element).
      Returns 0 on success, -1 if capacity is negative or allocation failed.

    rmint_add
      Inserts an element. Once the tree is full, the element replaces the
      current minimum only if it is larger; otherwise it is dropped.

    rmint_poll
      Removes the smallest kept element and stores it in *out.
      Returns 0 on success, -1 if the tree is empty (*out is untouched).

    rmint_destroy
      Releases the memory. The tree is left empty with capacity 0, so
      add/poll on it afterwards are safe no-ops.

NOTES

  * RMINT_LESS must be a strict weak ordering. With a custom RMINT_LESS on
    floating-point fields, NaNs break that rule unless you handle them.
    The default NaN handling does not work under -ffast-math.

  * Elements are copied by value into the tree.

  * Including twice with the same RMINT_NAME in one file redefines the
    struct and fails to compile; guard your wrapper header.

  * Not thread-safe. Each tree must not be accessed concurrently.

CREDITS

  Hugo Coto Florez -- design and implementation

*/

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>

#ifndef RMINT_H_
#define RMINT_H_
#define RMINT__CAT(a, b)  a##b
#define RMINT__XCAT(a, b) RMINT__CAT(a, b)
#define RMINT__FN(f)      RMINT__XCAT(RMINT_NAME, _##f)
#define RMINT__STRUCT     struct RMINT__XCAT(rmint_struct_, RMINT_NAME)
#endif

#ifndef RMINT_TYPE
#define RMINT_TYPE float
#endif

#ifndef RMINT_LESS
#define RMINT_LESS(a, b) ((a) < (b) || ((a) != (a) && (b) == (b)))
#endif

#ifndef RMINT_NAME
#define RMINT_NAME rmint
#endif

RMINT__STRUCT {
        RMINT_TYPE *items;
        long last_index;
        long capacity;
};

/* API */

int RMINT__FN(create)(RMINT__STRUCT *tree, long capacity);   // 0 ok, -1 error
void RMINT__FN(add)(RMINT__STRUCT *tree, RMINT_TYPE element); // Keep if among the K largest
int RMINT__FN(poll)(RMINT__STRUCT *tree, RMINT_TYPE *out);    // Pop minimum; 0 ok, -1 empty
void RMINT__FN(destroy)(RMINT__STRUCT *tree);                 // Release memory

#if defined(RMINT_IMPLEMENTATION)

static void
RMINT__FN(_swap)(RMINT__STRUCT *tree, long i, long j)
{
        RMINT_TYPE temp = tree->items[i];
        tree->items[i]  = tree->items[j];
        tree->items[j]  = temp;
}

static void
RMINT__FN(_fix_topward)(RMINT__STRUCT *tree, long current_index)
{
        while (current_index != 0) {
                long parent = (current_index - 1) / 2;
                if (!RMINT_LESS(tree->items[current_index], tree->items[parent]))
                        break;
                RMINT__FN(_swap)(tree, parent, current_index);
                current_index = parent;
        }
}

static void
RMINT__FN(_fix_backward)(RMINT__STRUCT *tree, long current_index)
{
        long childL, childR, smallest_child;

        while (current_index <= tree->last_index) {
                childL = current_index * 2 + 1;
                childR = current_index * 2 + 2;
                if (childL > tree->last_index) break;
                if (childR > tree->last_index) childR = childL;
                smallest_child = RMINT_LESS(tree->items[childR], tree->items[childL])
                               ? childR
                               : childL;
                if (!RMINT_LESS(tree->items[smallest_child], tree->items[current_index]))
                        break;
                RMINT__FN(_swap)(tree, current_index, smallest_child);
                current_index = smallest_child;
        }
}

int
RMINT__FN(create)(RMINT__STRUCT *tree, long capacity)
{
        tree->items      = NULL;
        tree->last_index = -1;
        tree->capacity   = 0;
        if (capacity < 0) return -1;
        // calloc checks capacity * size for overflow; +1 keeps capacity 0 from returning NULL
        tree->items = (RMINT_TYPE *) calloc((size_t) capacity + 1, sizeof(RMINT_TYPE));
        if (tree->items == NULL) return -1;
        tree->capacity = capacity;
        return 0;
}

void
RMINT__FN(destroy)(RMINT__STRUCT *tree)
{
        free(tree->items);
        tree->items      = NULL;
        tree->last_index = -1;
        tree->capacity   = 0;
}

int
RMINT__FN(poll)(RMINT__STRUCT *tree, RMINT_TYPE *out)
{
        if (tree->last_index < 0) return -1;
        *out = tree->items[0];
        RMINT__FN(_swap)(tree, 0, tree->last_index--);
        RMINT__FN(_fix_backward)(tree, 0);
        return 0;
}

void
RMINT__FN(add)(RMINT__STRUCT *tree, RMINT_TYPE element)
{
        if (tree->last_index + 1 == tree->capacity) {
                if (tree->capacity == 0 || !RMINT_LESS(tree->items[0], element)) return;
                tree->items[0] = element;
                RMINT__FN(_fix_backward)(tree, 0);
                return;
        }

        tree->items[++tree->last_index] = element;
        RMINT__FN(_fix_topward)(tree, tree->last_index);
}

#endif

#undef RMINT_TYPE
#undef RMINT_LESS
#undef RMINT_NAME
#undef RMINT_IMPLEMENTATION

#ifdef __cplusplus
}
#endif

/*
-----------------------------------------------------------------------------
This software is available under 2 licenses -- choose whichever you prefer.
-----------------------------------------------------------------------------
ALTERNATIVE A - MIT License
Copyright (c) 2026 Hugo Coto Florez
Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:
The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
-----------------------------------------------------------------------------
ALTERNATIVE B - Public Domain (www.unlicense.org)
This is free and unencumbered software released into the public domain.
Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
software, either in source code form or as a compiled binary, for any purpose,
commercial or non-commercial, and by any means.
In jurisdictions that recognize copyright laws, the author or authors of this
software dedicate any and all copyright interest in the software to the public
domain. We make this dedication for the benefit of the public at large and to
the detriment of our heirs and successors. We intend this dedication to be an
overt act of relinquishment in perpetuity of all present and future rights to
this software under copyright law.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
-----------------------------------------------------------------------------
*/
