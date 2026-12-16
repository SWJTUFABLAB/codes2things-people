#include <stdio.h>

int main()
{
	int x;

	//scanf("%d", &x);
	x = 13;
	int i;
	int isPrime = 1;
	for (i = 2;i < x;i++) {
		if (x % i == 0) {
			isPrime = 0;
		}
	}
	if (isPrime = 0) {
		printf("是素数\n");
	}
	else {
		printf("不是素数\n");
	}
	return 0;
}