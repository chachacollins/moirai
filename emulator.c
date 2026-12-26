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
#define NEGATIVE_FLAG      0x80

static inline byte read_byte(word addr)
{
    return MEMORY[addr];
}

static inline void write_byte(word addr, byte b)
{
    MEMORY[addr] = b;
}

static word fetch_word()
{
    byte lo = read_byte(PC++);
    byte hi = read_byte(PC++);
    return (word)((hi << 8) | lo);
}

static void set_zn(byte value)
{
    PS &= ~(ZERO_FLAG | NEGATIVE_FLAG);
    if (value == 0) PS |= ZERO_FLAG;
    if (value & NEGATIVE_FLAG) PS |= NEGATIVE_FLAG;
}

#define LD(R) \
        static void LD##R##_IMM() \
        { \
            R = read_byte(PC++); \
            set_zn(R); \
        } \
        static void LD##R##_ZP() \
        { \
            R = read_byte(read_byte(PC++)); \
            set_zn(R); \
        } \
        static void LD##R##_ABS() \
        { \
            R = read_byte(fetch_word()); \
            set_zn(R); \
        } \
        typedef void ld_##R##_imm_semi_t

#define LD_X_ADDRESSING(R) \
        static void LD##R##_ZPX() \
        { \
            word addr = read_byte(PC++) + X; \
            R = read_byte(addr); \
            set_zn(R); \
        } \
        static void LD##R##_ABSX() \
        { \
            word addr = fetch_word() + X; \
            R = read_byte(addr); \
            set_zn(R); \
        } \
        typedef void ld_##R##_x_semi_t

#define LD_Y_ADDRESSING(R) \
        static void LD##R##_ABSY() \
        { \
            word addr = fetch_word() + Y; \
            R = read_byte(addr); \
            set_zn(R); \
        } \
        typedef void ld_##R##_y_semi_t

LD(A);
LD_X_ADDRESSING(A);
LD_Y_ADDRESSING(A);

static void LDA_INDX()
{
    byte zp = read_byte(PC++) + X;
    byte lo = read_byte(zp);
    byte hi = read_byte((byte)(zp + 1));
    A = read_byte((word)((hi << 8) | lo));
    set_zn(A);
}

static void LDA_INDY()
{
    byte zp = read_byte(PC++);
    byte lo = read_byte(zp);
    byte hi = read_byte((byte)(zp + 1));
    word base = (word)((hi << 8) | lo);
    A = read_byte((word)(base + Y)); 
    set_zn(A);
}

LD(X);
LD_Y_ADDRESSING(X);

static void LDX_ZPY()
{
    word addr = read_byte(PC++) + Y;
    X = read_byte(addr);
    set_zn(X);
}

LD(Y);
LD_X_ADDRESSING(Y);

int main()
{
}
