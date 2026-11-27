#include<stdio.h>

extern void asmhello(long long int* sum, long long int a, long long int b);

int main() {
	long long int sum, a, b;

	a = 55;
	b = 62;

	asmhello(&sum, a, b);

	printf("The sum is: %lld", sum);

	return 0;

}