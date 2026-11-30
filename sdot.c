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

int main(void) {
	SetConsoleOutputCP(CP_UTF8);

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

		float diff = fabsf(sdot_res_c - sdot_res_asm);
		float rel_err = (fabsf(sdot_res_c) > 0.0f) ? (diff / fabsf(sdot_res_c)) : diff;


		char header[128], col1[32], col2[32], col3[32], status_msg[128];

		snprintf(header, sizeof(header), "Vector Size: n = 2^%d (%d elements, %.2f MB per vector)",
			exp, n, bytes / (1024.0 * 1024.0));

		printf("┌───────────────────────────────────────────────────────────────────────────────────────────┐\n");
		printf("│ %-89s │\n", header);
		printf("├──────────────────┬─────────────────────────────────┬──────────────────────────────────────┤\n");
		printf("│ %-16s │ %-31s │ %-36s │\n", "Kernel", "Dot Product (sdot)", "Avg Execution Time (ms)");
		printf("├──────────────────┼─────────────────────────────────┼──────────────────────────────────────┤\n");


		// Results of C Kernel
		snprintf(col1, sizeof(col1), "C Version");
		snprintf(col2, sizeof(col2), "%.6f", sdot_res_c);
		snprintf(col3, sizeof(col3), "%.6f ms", avg_time_c);
		printf("│ %-16s │ %-31s │ %-36s │\n", col1, col2, col3);


		// Results of x86-64 Assembly Kernel
		snprintf(col1, sizeof(col1), "x86-64 Version");
		snprintf(col2, sizeof(col2), "%.6f", sdot_res_asm);
		snprintf(col3, sizeof(col3), "%.6f ms", avg_time_asm);
		printf("│ %-16s │ %-31s │ %-36s │\n", col1, col2, col3);
		printf("├──────────────────┴─────────────────────────────────┴──────────────────────────────────────┤\n");

		
		if (rel_err < 1e-4f) {
			snprintf(status_msg, sizeof(status_msg), "(x86-64 kernel output is correct; diff = %.6f)", diff);
			printf("│ Correctness Check: \033[92mPASSED\033[0m %-63s │\n", status_msg);
		}
		else {
			snprintf(status_msg, sizeof(status_msg), "(diff = %.6f)", diff);
			printf("│ Correctness Check: \033[91mMISMATCH\033[0m %-61s │\n", status_msg);
		}

		printf("└───────────────────────────────────────────────────────────────────────────────────────────┘\n\n");

		free(A);
		free(B);
	}

	return 0;

}