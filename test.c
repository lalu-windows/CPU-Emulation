#include <stdio.h>
#include <stdint.h>
int main(void){
	uint8_t flag = 0b11010101;
	uint8_t mask = 0b00000100;
	bool result = (uint8_t)flag&mask;
	printf("%b %b", flag, mask);
	printf("\n");
	printf("%b", result);
	return 0;
}

