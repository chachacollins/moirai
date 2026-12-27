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

static word fetch_word(void)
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

CPUDEF void AND_IMM(void)
{
    A &= read_byte(PC++);
    set_zn(A);
}

CPUDEF void AND_ZP(void)
{
    A &= read_byte(read_byte(PC++));
    set_zn(A);
}

CPUDEF void AND_ZPX(void)
{
    byte addr = read_byte(PC++) + X;
    A &= read_byte(addr);
    set_zn(A);
}

CPUDEF void AND_ABS(void)
{
    A &= read_byte(fetch_word());
    set_zn(A);
}

CPUDEF void AND_ABSX(void)
{
    word addr = fetch_word() + X;
    A &= read_byte(addr);
    set_zn(A);
}

CPUDEF void AND_ABSY(void)
{
    word addr = fetch_word() + Y;
    A &= read_byte(addr);
    set_zn(A);
}

CPUDEF void AND_INDX(void)
{
    byte zp = read_byte(PC++) + X;
    byte lo = read_byte(zp);
    byte hi = read_byte((byte)(zp + 1));
    A &= read_byte((word)((hi << 8) | lo));
    set_zn(A);
}

CPUDEF void AND_INDY(void)
{
    byte zp = read_byte(PC++);
    byte lo = read_byte(zp);
    byte hi = read_byte((byte)(zp + 1));
    word base = (word)((hi << 8) | lo);
    A &= read_byte((word)(base + Y)); 
    set_zn(A);
}

CPUDEF void CLC(void)
{
    PS &= ~CARRY_FLAG;
}

CPUDEF void CLD(void)
{
    PS &= ~DECIMAL_MODE;
}

CPUDEF void CLI(void)
{
    PS &= ~INTERRUPT_DISABLE;
}

CPUDEF void CLV(void)
{
    PS &= ~OVERFLOW_FLAG;
}

#define DE(R) \
    CPUDEF void DE##R(void) \
    {\
        R--; \
        set_zn(R); \
    }\
    typedef void de_##R##_semi_t

DE(X);
DE(Y);

#define IN(R) \
    CPUDEF void IN##R(void) \
    {\
        R++; \
        set_zn(R); \
    }\
    typedef void in_##R##_semi_t

IN(X);
IN(Y);

#define LD(R) \
        CPUDEF void LD##R##_IMM(void) \
        { \
            R = read_byte(PC++); \
            set_zn(R); \
        } \
        CPUDEF void LD##R##_ZP(void) \
        { \
            R = read_byte(read_byte(PC++)); \
            set_zn(R); \
        } \
        CPUDEF void LD##R##_ABS(void) \
        { \
            R = read_byte(fetch_word()); \
            set_zn(R); \
        } \
        typedef void ld_##R##_imm_semi_t

#define LD_X_ADDRESSING(R) \
        CPUDEF void LD##R##_ZPX(void) \
        { \
            byte addr = read_byte(PC++) + X; \
            R = read_byte(addr); \
            set_zn(R); \
        } \
        CPUDEF void LD##R##_ABSX(void) \
        { \
            word addr = fetch_word() + X; \
            R = read_byte(addr); \
            set_zn(R); \
        } \
        typedef void ld_##R##_x_semi_t

#define LD_Y_ADDRESSING(R) \
        CPUDEF void LD##R##_ABSY(void) \
        { \
            word addr = fetch_word() + Y; \
            R = read_byte(addr); \
            set_zn(R); \
        } \
        typedef void ld_##R##_y_semi_t

LD(A);
LD_X_ADDRESSING(A);
LD_Y_ADDRESSING(A);

CPUDEF void LDA_INDX(void)
{
    byte zp = read_byte(PC++) + X;
    byte lo = read_byte(zp);
    byte hi = read_byte((byte)(zp + 1));
    A = read_byte((word)((hi << 8) | lo));
    set_zn(A);
}

CPUDEF void LDA_INDY(void)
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

CPUDEF void LDX_ZPY(void)
{
    byte addr = read_byte(PC++) + Y;
    X = read_byte(addr);
    set_zn(X);
}

LD(Y);
LD_X_ADDRESSING(Y);

#define T(SRC, DST) \
        CPUDEF void T##SRC##DST(void) \
        {\
            DST = SRC; \
            set_zn(DST); \
        }\
        typedef void t_##SRC##DST##_semi_t

CPUDEF void NOP(void) {}

T(A,X);
T(A,Y);
T(S,X);
T(X,A);
T(X,S);
T(Y,A);
