#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

// Your allocation function (from previous messages)
bool** Alloc2DBoolArray(int rows, int cols) {
    bool** array = malloc(rows * sizeof(bool*));
    if (!array) return NULL;
    
    bool* data = calloc(rows * cols, sizeof(bool));  // zero-init for easier testing
    if (!data) {
        free(array);
        return NULL;
    }
    
    for (int i = 0; i < rows; i++)
        array[i] = data + i * cols;
    
    return array;
}

void Free2DBoolArray(bool** array) {
    if (!array) return;
    free(array[0]);
    free(array);
}

// Your function (slightly cleaned up naming)
void Fill2DArrayWithRandomAndGhostValues(bool** array2D, int rows, int cols, int percent) {
    if (percent < 0 || percent > 100) {
        printf("Error! Percent should be between 0 and 100.\nValue: %d\n", percent);
        return;
    }

    for (int i = 1; i < rows - 1; i++) {
        for (int j = 1; j < cols - 1; j++) {
            array2D[i][j] = (rand() % 100 < percent);
        }
    }
}

void print_grid(bool** grid, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            printf("%d ", grid[i][j] ? 1 : 0);
        }
        printf("\n");
    }
    printf("\n");
}

// ───────────────────────────────────────────────
//                Simple test cases
// ───────────────────────────────────────────────

int main() {
    srand(time(NULL));  // Initialize random seed once

    // Test 1: Small grid - should see border all 0s
    printf("Test 1: 5×7 grid, 40%% density (border should stay 0)\n");
    bool** g1 = Alloc2DBoolArray(5, 7);
    if (g1) {
        Fill2DArrayWithRandomAndGhostValues(g1, 5, 7, 40);
        print_grid(g1, 5, 7);
        Free2DBoolArray(g1);
    }

    // Test 2: Very small grid (too small for inner area)
    printf("Test 2: 2×2 grid - nothing should change (no inner cells)\n");
    bool** g2 = Alloc2DBoolArray(2, 2);
    if (g2) {
        Fill2DArrayWithRandomAndGhostValues(g2, 2, 2, 80);
        print_grid(g2, 2, 2);
        Free2DBoolArray(g2);
    }

    // Test 3: 3×3 grid - only center cell should change
    printf("Test 3: 3×3 grid, 100%% (only center should be 1)\n");
    bool** g3 = Alloc2DBoolArray(3, 3);
    if (g3) {
        Fill2DArrayWithRandomAndGhostValues(g3, 3, 3, 100);
        print_grid(g3, 3, 3);
        Free2DBoolArray(g3);
    }

    // Test 4: Larger grid, low density
    printf("Test 4: 6×8 grid, only ~5%% density\n");
    bool** g4 = Alloc2DBoolArray(6, 8);
    if (g4) {
        Fill2DArrayWithRandomAndGhostValues(g4, 6, 8, 50);
        print_grid(g4, 6, 8);
        Free2DBoolArray(g4);
    }

    return 0;
}