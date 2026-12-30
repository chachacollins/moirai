#include <assert.h>
#include <stdint.h>

//TODO: add cycles for the instructions

typedef uint8_t   byte;
typedef uint16_t  word;

#ifndef CPUDEF
#define CPUDEF
#endif

word PC;
byte S, A, X, Y, P;

#define RESET_FLAGS() P = 0x00
#define CARRY_FLAG         0x01
#define ZERO_FLAG          0x02
#define INTERRUPT_DISABLE  0x04
#define DECIMAL_MODE       0x08
#define BRK                0x10
#define OVERFLOW_FLAG      0x40
#define NEGATIVE_FLAG      0x80

#define STACK_TOP 0x01FF
#define STACK_BOT 0x0100
#define SET_STACK() S = 0xFF

#define ADDR_LIST(X, R) \
    X(R, ABS)\
    X(R, ABSX)\
    X(R, ABSY)\
    X(R, IMM)\
    X(R, IND)\
    X(R, INDX)\
    X(R, INDY)\
    X(R, REL)\
    X(R, ZP)\
    X(R, ZPX)\
    X(R, ZPY)

enum Addressing {
#define ENUM_ENTRY(R, addr) addr,
    ADDR_LIST(ENUM_ENTRY, )
#undef ENUM_ENTRY
};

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
    P &= ~(ZERO_FLAG | NEGATIVE_FLAG);
    if (value == 0) P |= ZERO_FLAG;
    if (value & NEGATIVE_FLAG) P |= NEGATIVE_FLAG;
}

static void set_overflow(byte reg, byte x, byte y)
{
    P &= ~(OVERFLOW_FLAG | CARRY_FLAG);
    if ((reg ^ x ^ y) >> 7) P |= (OVERFLOW_FLAG | CARRY_FLAG);
}

static byte read_value_based_on_addressing(enum Addressing mode)
{
    switch (mode) {
        case ABS : return read_byte(fetch_word());
        case ABSX: return read_byte(fetch_word() + X);
        case ABSY: return read_byte(fetch_word() + Y);
        case IMM : return read_byte(PC++);
        case IND : assert(0 && "UNIMPLEMENTED");
        case INDX: {
            byte zp = read_byte(PC++) + X;
            byte lo = read_byte(zp);
            byte hi = read_byte((byte)(zp + 1));
            return read_byte((word)((hi << 8) | lo));
        }
        case INDY: {
            byte zp = read_byte(PC++);
            byte lo = read_byte(zp);
            byte hi = read_byte((byte)(zp + 1));
            word base = (word)((hi << 8) | lo);
            return read_byte((word)(base + Y));
        }
        case REL : assert(0 && "UNIMPLEMENTED");
        case ZP  : return read_byte(read_byte(PC++));
        case ZPX : return read_byte((byte)(read_byte(PC++) + X));
        case ZPY : return read_byte((byte)(read_byte(PC++) + Y));
        default: assert(0 && "UNREACHABLE");
    }
}

#define ADC(R, ADDR) \
    CPUDEF void ADC_##ADDR(void) \
    { \
        byte v = read_value_based_on_addressing(ADDR);\
        byte u = A;\
        A = u + v + !!(P & CARRY_FLAG);\
        set_overflow(A, u, v);\
        set_zn(A);\
    }

ADDR_LIST(ADC, )
#undef ADC

#define AND(R, ADDR) \
    CPUDEF void AND_##ADDR(void) \
    { \
        A &= read_value_based_on_addressing(ADDR); \
        set_zn(A); \
    }

ADDR_LIST(AND, )
#undef AND

CPUDEF void CLC(void)
{
    P &= ~CARRY_FLAG;
}

CPUDEF void CLD(void)
{
    P &= ~DECIMAL_MODE;
}

CPUDEF void CLI(void)
{
    P &= ~INTERRUPT_DISABLE;
}

CPUDEF void CLV(void)
{
    P &= ~OVERFLOW_FLAG;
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

#define EOR(R, ADDR) \
    CPUDEF void EOR_##ADDR(void) \
    { \
        A ^= read_value_based_on_addressing(ADDR); \
        set_zn(A); \
    }

ADDR_LIST(EOR, )
#undef EOR

#define IN(R) \
    CPUDEF void IN##R(void) \
    {\
        R++; \
        set_zn(R); \
    }\
    typedef void in_##R##_semi_t

IN(X);
IN(Y);

#define LD(R, ADDR) \
    CPUDEF void LD##R##_##ADDR(void) \
    { \
        R = read_value_based_on_addressing(ADDR); \
        set_zn(R); \
    }

ADDR_LIST(LD, A)
ADDR_LIST(LD, X)
ADDR_LIST(LD, Y)
#undef LD

#define T(SRC, DST) \
        CPUDEF void T##SRC##DST(void) \
        {\
            DST = SRC; \
            set_zn(DST); \
        }\
        typedef void t_##SRC##DST##_semi_t

CPUDEF void NOP(void) {}

#define ORA(R, ADDR) \
    CPUDEF void ORA_##ADDR(void) \
    { \
        A |= read_value_based_on_addressing(ADDR); \
        set_zn(A); \
    }

ADDR_LIST(ORA, )
#undef ORA

#define STACK_ADDR(s) (word)(0x01 << 8) | S

CPUDEF void PHA(void)
{
    word addr = STACK_ADDR(S);
    assert(STACK_BOT <= addr && addr <= STACK_TOP);
    write_byte(addr, A);
    S--;
}

CPUDEF void PHP(void)
{
    word addr = STACK_ADDR(S);
    assert(STACK_BOT <= addr && addr <= STACK_TOP);
    write_byte(addr, P);
    S--;
}

CPUDEF void PLA(void)
{
    word addr = STACK_ADDR(S);
    assert(STACK_BOT <= addr && addr <= STACK_TOP);
    A = read_byte(addr);
    set_zn(A);
    S++;
}

CPUDEF void PLP(void)
{
    word addr = STACK_ADDR(S);
    assert(STACK_BOT <= addr && addr <= STACK_TOP);
    P = read_byte(addr);
    S++;
}

CPUDEF void SEC(void)
{
    P |= CARRY_FLAG;
}

CPUDEF void SED(void)
{
    P |= DECIMAL_MODE;
}

CPUDEF void SEI(void)
{
    P |= INTERRUPT_DISABLE;
}

T(A,X);
T(A,Y);
T(S,X);
T(X,A);
T(X,S);
T(Y,A);
