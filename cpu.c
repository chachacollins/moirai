#include <stdint.h>

typedef uint8_t   byte;
typedef uint16_t  word;

#ifndef CPUDEF
#define CPUDEF
#endif

word PC;
byte S, A, X, Y, PS;

#define RESET_FLAGS() PS = 0x00
#define CARRY_FLAG         0x01
#define ZERO_FLAG          0x02
#define INTERRUPT_DISABLE  0x04
#define DECIMAL_MODE       0x08
#define BRK                0x10
#define OVERFLOW_FLAG      0x20
#define NEGATIVE_FLAG      0x80

byte read_byte(word addr);

void write_byte(word addr, byte b);

CPUDEF word fetch_word()
{
    byte lo = read_byte(PC++);
    byte hi = read_byte(PC++);
    return (word)((hi << 8) | lo);
}

CPUDEF void set_zn(byte value)
{
    PS &= ~(ZERO_FLAG | NEGATIVE_FLAG);
    if (value == 0) PS |= ZERO_FLAG;
    if (value & NEGATIVE_FLAG) PS |= NEGATIVE_FLAG;
}

CPUDEF void CLC()
{
    PS &= ~CARRY_FLAG;
}

CPUDEF void CLD()
{
    PS &= ~DECIMAL_MODE;
}

CPUDEF void CLI()
{
    PS &= ~INTERRUPT_DISABLE;
}

CPUDEF void CLV()
{
    PS &= ~OVERFLOW_FLAG;
}

#define DE(R) \
    CPUDEF void DE##R() \
    {\
        R--; \
        set_zn(R); \
    }\
    typedef void de_##R##_semi_t

DE(X);
DE(Y);

#define IN(R) \
    CPUDEF void IN##R() \
    {\
        R++; \
        set_zn(R); \
    }\
    typedef void in_##R##_semi_t

IN(X);
IN(Y);

#define LD(R) \
        CPUDEF void LD##R##_IMM() \
        { \
            R = read_byte(PC++); \
            set_zn(R); \
        } \
        CPUDEF void LD##R##_ZP() \
        { \
            R = read_byte(read_byte(PC++)); \
            set_zn(R); \
        } \
        CPUDEF void LD##R##_ABS() \
        { \
            R = read_byte(fetch_word()); \
            set_zn(R); \
        } \
        typedef void ld_##R##_imm_semi_t

#define LD_X_ADDRESSING(R) \
        CPUDEF void LD##R##_ZPX() \
        { \
            byte addr = read_byte(PC++) + X; \
            R = read_byte(addr); \
            set_zn(R); \
        } \
        CPUDEF void LD##R##_ABSX() \
        { \
            word addr = fetch_word() + X; \
            R = read_byte(addr); \
            set_zn(R); \
        } \
        typedef void ld_##R##_x_semi_t

#define LD_Y_ADDRESSING(R) \
        CPUDEF void LD##R##_ABSY() \
        { \
            word addr = fetch_word() + Y; \
            R = read_byte(addr); \
            set_zn(R); \
        } \
        typedef void ld_##R##_y_semi_t

LD(A);
LD_X_ADDRESSING(A);
LD_Y_ADDRESSING(A);

CPUDEF void LDA_INDX()
{
    byte zp = read_byte(PC++) + X;
    byte lo = read_byte(zp);
    byte hi = read_byte((byte)(zp + 1));
    A = read_byte((word)((hi << 8) | lo));
    set_zn(A);
}

CPUDEF void LDA_INDY()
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

CPUDEF void LDX_ZPY()
{
    byte addr = read_byte(PC++) + Y;
    X = read_byte(addr);
    set_zn(X);
}

LD(Y);
LD_X_ADDRESSING(Y);

#define T(SRC, DST) \
        CPUDEF void T##SRC####DST() \
        {\
            DST = SRC; \
            set_zn(DST); \
        }\
        typedef void t_##SRC####DST##_semi_t

CPUDEF void NOP() {}

T(A,X);
T(A,Y);
T(S,X);
T(X,A);
T(X,S);
T(Y,A);
