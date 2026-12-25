#include <stdio.h>
#include <stdint.h>

typedef uint8_t   byte;
typedef uint16_t  word;

#define MEMORY_SIZE 64 * 1024
static byte MEMORY[MEMORY_SIZE];

word PC;
byte SP, A, X, Y, PS;

#define RESET_FLAGS() PS = 0x00
#define CARRY_FLAG         0x01
#define ZERO_FLAG          0x02
#define INTERRUPT_DISABLE  0x04
#define DECIMAL_MODE       0x08
#define BRK                0x10
#define OVERFLOW_FLAG      0x20
#define NEGATIVE_FLAG      0x40

int main()
{
    printf("%08b\n", CARRY_FLAG);
    printf("%08b\n", ZERO_FLAG);
    printf("%08b\n", INTERRUPT_DISABLE);
    printf("%08b\n", DECIMAL_MODE     );
    printf("%08b\n", BRK              );
    printf("%08b\n", OVERFLOW_FLAG    );
    printf("%08b\n", NEGATIVE_FLAG    );
    RESET_FLAGS();
    printf("PS = %08b\n", PS);
    PS |= CARRY_FLAG;
    printf("PS = %08b\n", PS);
    PS |= NEGATIVE_FLAG;
    printf("PS = %08b\n", PS);
}
