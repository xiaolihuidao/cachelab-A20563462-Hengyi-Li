/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"
/* Helper function declaration: Check if B is the transpose of A */
int is_transpose(int M, int N, int A[N][M], int B[M][N]);
/*
 * transpose_submit - Cache-optimized transpose function for grading
 * The description string must not be modified ("Transpose submission"), otherwise the automatic grader will not recognize it
 * Optimized for 32×32 (8×8 blocking), 64×64 (8×8 blocking + 4×4 sub-blocking), 61×67 (11×11 blocking)
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    if (M == 32 && N == 32) {
        int i, j, k;
        for (i = 0; i < 32; i += 8) {
            for (j = 0; j < 32; j += 8) {
                /* Process each row of an 8×8 block */
                for (k = i; k < i + 8; k++) {
                    int a0 = A[k][j];
                    int a1 = A[k][j + 1];
                    int a2 = A[k][j + 2];
                    int a3 = A[k][j + 3];
                    int a4 = A[k][j + 4];
                    int a5 = A[k][j + 5];
                    int a6 = A[k][j + 6];
                    int a7 = A[k][j + 7];

                    B[j][k] = a0;
                    B[j + 1][k] = a1;
                    B[j + 2][k] = a2;
                    B[j + 3][k] = a3;
                    B[j + 4][k] = a4;
                    B[j + 5][k] = a5;
                    B[j + 6][k] = a6;
                    B[j + 7][k] = a7;
                }
            }
        }
    }
    /*
     * Case 2: 64×64 matrix
     *
     * Standard 8×8 blocking performs poorly because of conflict misses.
     * Solution: split each 8×8 block into two 4×8 halves.
     * First copy upper 4 rows, then swap data between A and B
     * to avoid conflict in the direct-mapped cache.
     */
    else if (M == 64 && N == 64) {
        int i, j, k;
        for (i = 0; i < 64; i += 8) {
            for (j = 0; j < 64; j += 8) {
                /* Step 1: Copy top-left 4×8 block */
                for (k = 0; k < 4; k++) {
                    int a0 = A[i + k][j];
                    int a1 = A[i + k][j + 1];
                    int a2 = A[i + k][j + 2];
                    int a3 = A[i + k][j + 3];
                    int a4 = A[i + k][j + 4];
                    int a5 = A[i + k][j + 5];
                    int a6 = A[i + k][j + 6];
                    int a7 = A[i + k][j + 7];
                    /* Write first 4 elements to B's top-left quadrant */
                    B[j][i + k] = a0;
                    B[j + 1][i + k] = a1;
                    B[j + 2][i + k] = a2;
                    B[j + 3][i + k] = a3;
                    /* Temporarily write last 4 elements to bottom-left quadrant */
                    B[j][i + k + 4] = a4;
                    B[j + 1][i + k + 4] = a5;
                    B[j + 2][i + k + 4] = a6;
                    B[j + 3][i + k + 4] = a7;
                }
                /* Temporarily write last 4 elements to bottom-left quadrant */   
                for (k = 0; k < 4; k++) {
                    int b0 = B[j + k][i + 4];
                    int b1 = B[j + k][i + 5];
                    int b2 = B[j + k][i + 6];
                    int b3 = B[j + k][i + 7];
                    
                    int a4 = A[i + 4][j + k];
                    int a5 = A[i + 5][j + k];
                    int a6 = A[i + 6][j + k];
                    int a7 = A[i + 7][j + k];
                    /* Replace */
                    B[j + k][i + 4] = a4;
                    B[j + k][i + 5] = a5;
                    B[j + k][i + 6] = a6;
                    B[j + k][i + 7] = a7;
                    /* Move old data to the right place */
                    B[j + k + 4][i] = b0;
                    B[j + k + 4][i + 1] = b1;
                    B[j + k + 4][i + 2] = b2;
                    B[j + k + 4][i + 3] = b3;
                }
                /* Step 3: Copy bottom-right 4×4 block */   
                for (k = 4; k < 8; k++) {
                    int a0 = A[i + k][j + 4];
                    int a1 = A[i + k][j + 5];
                    int a2 = A[i + k][j + 6];
                    int a3 = A[i + k][j + 7];

                    B[j + 4][i + k] = a0;
                    B[j + 5][i + k] = a1;
                    B[j + 6][i + k] = a2;
                    B[j + 7][i + k] = a3;
                }
            }
        }
    }
    /*
     * Case 3: All other matrix sizes (e.g., 61×67)
     *
     * Use standard 8×8 blocking.
     * This greatly reduces conflict misses for irregular sizes.
     */
    else {
        int i, j, k, l;
        for (i = 0; i < N; i +=17) {
            for (j = 0; j < M; j += 17) {

                int r_end = (i + 17 < N) ? (i + 17) : N;
                int c_end = (j + 17 < M) ? (j + 17) : M;

                for (k = i; k < r_end; k++) {
                    for (l = j; l < c_end; l++) {
                        B[l][k] = A[k][l];
                    }
                }
            }
        }
    }
}
/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;
    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }
}
/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);
    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);
}

