/* @orig func_0012E9C0 0x0012E9C0 */
#include "ps2types.h"

/*
 * QuickSort implementation sorting an array of pointers to objects/structs
 * based on a float key located at offset 4 of each element.
 * The array is located at offset 0xfa0 (4000) of the context structure.
 */

extern void fx_sort_draw_list(void *ctx, s32 left, s32 right);

void fx_sort_draw_list(void *ctx, s32 left, s32 right)
{
    s32 i;
    s32 j;
    void **arr;
    void **left_ptr;
    void **right_ptr;
    f32 pivot;

    if (left < right) {
        arr = (void **)((u8 *)ctx + 0xfa0);
        left_ptr = &arr[left];
        right_ptr = &arr[right];
        pivot = *(f32 *)((u8 *)arr[(left + right) >> 1] + 4);

        i = left;
        j = right;

        if (left <= right) {
            do {
                while (i < right && *(f32 *)((u8 *)*left_ptr + 4) > pivot) {
                    i++;
                    left_ptr++;
                }

                while (left < j && *(f32 *)((u8 *)*right_ptr + 4) < pivot) {
                    j--;
                    right_ptr--;
                }

                if (i <= j) {
                    void *temp = *left_ptr;
                    i++;
                    j--;
                    *left_ptr = *right_ptr;
                    *right_ptr = temp;
                    left_ptr++;
                    right_ptr--;
                }
            } while (i <= j);
        }

        if (left < j) {
            fx_sort_draw_list(ctx, left, j);
        }
        if (i < right) {
            fx_sort_draw_list(ctx, i, right);
        }
    }
}
