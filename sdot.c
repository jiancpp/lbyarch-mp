#include<stdio.h>
#include<stdlib.h>
#include<math.h>
#include<windows.h>

extern void sdot_asm(int n, float* A, float* B, float* sdot);

void sdot_c(int n, float* A, float* B, float* sdot) {
	float sum = 0.0f;
	for (int i = 0; i < n; i++) {
		sum += A[i] * B[i];
	}
	*sdot = sum;
}

double get_time_ms(LARGE_INTEGER start, LARGE_INTEGER end, LARGE_INTEGER freq) {
	return (double)(end.QuadPart - start.QuadPart) * 1000.0 / (double)freq.QuadPart;
}

int main() {

	// Test cases: exponent sizes
	int exponents[] = { 20, 24, 28 };
	int num_sizes = 3;
	int runs = 20;

	LARGE_INTEGER freq, start, end;
	QueryPerformanceFrequency(&freq);		// retrieve tick rate
	
	srand(43);

	for (int s = 0; s < num_sizes; s++) {
		// Get vector size and required size in memory for malloc
		int exp = exponents[s];
		int n = 1 << exp;
		size_t bytes = (size_t)n * sizeof(float);

		printf("==================================================\n");
		printf("Vector Size: n = 2^%d (%d elements, %.2f MB per vector)\n\n",
			exp, n, bytes / (1024.0 * 1024.0));

		float* A = (float*)malloc(bytes);
		float* B = (float*)malloc(bytes);

		if (!A || !B) {
			printf("Memory allocation for vectors failed!");
			free(A);
			free(B);
			continue;
		}

		for (int i = 0; i < n; i++) {
			A[i] = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
			B[i] = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
		}

		float sdot_res_c = 0.0f;
		float sdot_res_asm = 0.0f;
		double total_time_c = 0.0;
		double total_time_asm = 0.0;


		// Get time for C Kernel
		for (int r = 0; r < runs; r++) {
			QueryPerformanceCounter(&start);
			sdot_c(n, A, B, &sdot_res_c);
			QueryPerformanceCounter(&end);
			total_time_c += get_time_ms(start, end, freq);
		}

		for (int r = 0; r < runs; r++) {
			QueryPerformanceCounter(&start);
			sdot_asm(n, A, B, &sdot_res_asm);
			QueryPerformanceCounter(&end);
			total_time_asm += get_time_ms(start, end, freq);
		}

		double avg_time_c = total_time_c / runs;
		double avg_time_asm = total_time_asm / runs;

		printf("[C Version]      sdot = %.6f | Avg Time: %.6f ms\n", sdot_res_c, avg_time_c);
		printf("[x86-64 Version] sdot = %.6f | Avg Time: %.6f ms\n", sdot_res_asm, avg_time_asm);


		float diff = fabsf(sdot_res_c - sdot_res_asm);
		float rel_err = (fabsf(sdot_res_c) > 0.0f) ? (diff / fabsf(sdot_res_c)) : diff;

		if (rel_err < 1e-4f) {
			printf("Correctness Check: PASSED (x86-64 kernel output is correct; diff = %.6f)\n\n", diff);
		}
		else {
			printf("Correctness Check: MISMATCH (diff = %.6f)\n\n", diff);
		}

		free(A);
		free(B);
	}

	return 0;

}