#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu.c"

typedef void(*test_fn)(void);

#define TEST(fn) \
    static void fn(void); \
    static test_fn const fn##_ptr \
        __attribute__((used, section("test_fns"))) = fn; \
    static void fn(void)

extern test_fn const __start_test_fns[];
extern test_fn const __stop_test_fns[];

#define MEMORY_SIZE (1 << 16)

byte MEMORY[MEMORY_SIZE];

byte read_byte(word addr)
{
    return MEMORY[addr];
}

void write_byte(word addr, byte b)
{
    MEMORY[addr] = b;
}

static int number_of_tests_passed = 0;
static int number_of_tests_failed = 0;

#define CALL_INSTR_AND_ASSERT_FLAG_VAL(INSTR, FLAG, EXPECTED_VALUE) \
    do { \
        INSTR(); \
        if (!!(P & FLAG) != !!(EXPECTED_VALUE))  { \
            fprintf(stderr, "\x1b[1;31mFAILED:%s:(%s):%d\x1b[0m expected flag %s to have %u but instead has %u\n", \
                    __func__, #INSTR, __LINE__, #FLAG, EXPECTED_VALUE, !!(P & FLAG)); \
            number_of_tests_failed++; \
        } else { number_of_tests_passed++; } \
    } while(0)

#define CALL_INSTR_AND_ASSERT_MEM_VAL(INSTR, MEM, EXPECTED_VALUE) \
    do { \
        INSTR(); \
        if (MEMORY[MEM] != EXPECTED_VALUE) { \
            fprintf(stderr, "\x1b[1;31mFAILED:%s:(%s):%d\x1b[0m expected addr %0x to have %u but instead has %u\n", \
                    __func__, #INSTR, __LINE__, MEM, EXPECTED_VALUE, MEMORY[MEM]); \
            number_of_tests_failed++; \
        } else { number_of_tests_passed++; } \
    } while(0)

#define CALL_INSTR_AND_ASSERT_REG_VAL(INSTR, REG, EXPECTED_VALUE) \
    do { \
        INSTR(); \
        if (REG != EXPECTED_VALUE) { \
            fprintf(stderr, "\x1b[1;31mFAILED:%s:(%s):%d\x1b[0m expected reg %s to have %u but instead has %u\n", \
                    __func__, #INSTR, __LINE__, #REG, EXPECTED_VALUE, REG); \
            number_of_tests_failed++; \
        } else { number_of_tests_passed++; } \
    } while(0)

typedef struct {
    byte memory_val, A, X, Y, P;
    word PC;
} TestParams;

//TODO: introduce more setup helper functions

static void _setup_tests(TestParams tp)
{
    SET_STACK();
    RESET_FLAGS();
    memset(MEMORY, tp.memory_val, MEMORY_SIZE);
    PC = tp.PC;
    A = tp.A;
    X = tp.X;
    Y = tp.Y;
    P = tp.P;
}

static void _setup_zp_test(word zp_addr, byte zp_val, TestParams tp)
{
    _setup_tests(tp);
    MEMORY[PC] = zp_addr;
    MEMORY[(byte)zp_addr] = zp_val;
}

static void _setup_zpx_test(word zp_addr, byte zp_val, TestParams tp)
{
    _setup_tests(tp);
    MEMORY[PC] = zp_addr;
    MEMORY[(byte)(zp_addr + X)] = zp_val;
}

static void _setup_abs_test(word abs_addr, byte abs_val, TestParams tp)
{
    _setup_tests(tp);
    MEMORY[PC+0] = (byte)(abs_addr & 0XFF);
    MEMORY[PC+1] = (byte)((abs_addr >> 8) & 0XFF);
    MEMORY[abs_addr] = abs_val;
}

static void _setup_absx_test(word abs_addr, byte abs_val, TestParams tp)
{
    _setup_tests(tp);
    MEMORY[PC+0] = (byte)(abs_addr & 0XFF);
    MEMORY[PC+1] = (byte)((abs_addr >> 8) & 0XFF);
    MEMORY[abs_addr+X] = abs_val;
}

static void _setup_absy_test(word abs_addr, byte abs_val, TestParams tp)
{
    _setup_tests(tp);
    MEMORY[PC+0] = (byte)(abs_addr & 0XFF);
    MEMORY[PC+1] = (byte)((abs_addr >> 8) & 0XFF);
    MEMORY[abs_addr+Y] = abs_val;
}


static void _setup_indx_test(byte indx_addr, byte indx_val, TestParams tp)
{
    _setup_tests(tp);
    MEMORY[PC] = indx_addr;
    word addr = indx_addr + X;
    MEMORY[addr] = 0x34;
    MEMORY[addr+1] = 0x12;
    MEMORY[0x1234] = indx_val;
}

static void _setup_indy_test(byte indy_addr, byte indy_val, TestParams tp)
{
    _setup_tests(tp);
    MEMORY[PC] = indy_addr;
    MEMORY[indy_addr]   = 0x34;
    MEMORY[indy_addr+1] = 0x12;
    MEMORY[0x1234 + Y]  = indy_val;
}

#define setup_test(...) \
    _setup_tests((TestParams){.PC = 0x00FF, __VA_ARGS__});

#define setup_imm_test(...) \
    _setup_tests((TestParams){.PC = 0x00FF, __VA_ARGS__});

#define setup_zp_test(zp_addr, zp_val, ...) \
    _setup_zp_test(zp_addr, zp_val, (TestParams){.PC = 0x00FF, __VA_ARGS__});

#define setup_zpx_test(zp_addr, zp_val, ...) \
    _setup_zpx_test(zp_addr, zp_val, (TestParams){.PC = 0x00FF, __VA_ARGS__});

#define setup_abs_test(abs_addr, abs_val, ...) \
    _setup_abs_test(abs_addr, abs_val, (TestParams){.PC = 0x00FF, __VA_ARGS__});

#define setup_absx_test(abs_addr, abs_val, ...) \
    _setup_absx_test(abs_addr, abs_val, (TestParams){.PC = 0x00FF, __VA_ARGS__});

#define setup_absy_test(abs_addr, abs_val, ...) \
    _setup_absy_test(abs_addr, abs_val, (TestParams){.PC = 0x00FF, __VA_ARGS__});

#define setup_indx_test(indx_addr, indx_val, ...) \
    _setup_indx_test(indx_addr, indx_val, (TestParams){.PC = 0x00FF, __VA_ARGS__})

#define setup_indy_test(indy_addr, indy_val, ...) \
    _setup_indy_test(indy_addr, indy_val, (TestParams){.PC = 0x00FF, __VA_ARGS__})

TEST(adc_no_overflow)
{
    memset(MEMORY, 68, MEMORY_SIZE);
    PC = 0X00FF;
    A = 1;
    CALL_INSTR_AND_ASSERT_FLAG_VAL(ADC_IMM, CARRY_FLAG, 0);
    A = 1;
    CALL_INSTR_AND_ASSERT_FLAG_VAL(ADC_IMM, OVERFLOW_FLAG, 0);
}

TEST(adc_with_overflow)
{
    memset(MEMORY, UINT8_MAX, MEMORY_SIZE);
    PC = 0X00FF;
    A = UINT8_MAX;
    CALL_INSTR_AND_ASSERT_FLAG_VAL(ADC_IMM, CARRY_FLAG, 1);
    A = UINT8_MAX;
    CALL_INSTR_AND_ASSERT_FLAG_VAL(ADC_IMM, OVERFLOW_FLAG, 1);
}

TEST(adc_imm_instr)
{
    setup_imm_test(.memory_val = 0x41, .A = 0x04);
    CALL_INSTR_AND_ASSERT_REG_VAL(ADC_IMM, A, 0x45);
}

TEST(adc_zp_instr)
{
    setup_zp_test(0x00, 0x41, .A = 0x04, .memory_val = 0x42);
    CALL_INSTR_AND_ASSERT_REG_VAL(ADC_ZP, A, 0x45);
}

TEST(adc_zpx_instr)
{
    setup_zpx_test(0x80, 0x04, .memory_val = 0x80, .A = 0x41, .X = 0xFF);
    CALL_INSTR_AND_ASSERT_REG_VAL(ADC_ZPX, A, 0x45);
}

TEST(adc_abs_instr)
{
    setup_abs_test(0x1234, 0x04, .A = 0x41, .memory_val = 0x80);
    CALL_INSTR_AND_ASSERT_REG_VAL(ADC_ABS, A, 0x45);
}

TEST(adc_absx_instr)
{
    setup_absx_test(0x1234, 0x04, .A = 0x41, .X = 0x0A);
    CALL_INSTR_AND_ASSERT_REG_VAL(ADC_ABSX, A, 0x45);
}

TEST(adc_absy_instr)
{
    setup_absy_test(0x1234, 0x04, .A = 0x41, .Y = 0x0A);
    CALL_INSTR_AND_ASSERT_REG_VAL(ADC_ABSY, A, 0x45);
}

TEST(adc_indx_instr)
{
    setup_indx_test(0x00, 0x04, .X = 10, .A = 0x41);
    CALL_INSTR_AND_ASSERT_REG_VAL(ADC_INDX, A, 0x45);
}

TEST(adc_indy_instr)
{
    setup_indy_test(0x00, 0x04, .A = 0x41, .Y = 10);
    CALL_INSTR_AND_ASSERT_REG_VAL(ADC_INDY, A, 0x45);
}

TEST(and_imm_instr)
{
    setup_imm_test(.memory_val = 0x0F, .A = 0xF0);
    CALL_INSTR_AND_ASSERT_REG_VAL(AND_IMM, A, 0x00);
}

TEST(and_zp_instr)
{
    setup_zp_test(0x00, 0x0F, .A = 0xF0, .memory_val = 0x45);
    CALL_INSTR_AND_ASSERT_REG_VAL(AND_ZP, A, 0x00);
}

TEST(and_zpx_instr)
{
    setup_zpx_test(0x80, 0xF0, .memory_val = 0x80, .A = 0x0F, .X = 0xFF);
    CALL_INSTR_AND_ASSERT_REG_VAL(AND_ZPX, A, 0);
}

TEST(and_abs_instr)
{
    setup_abs_test(0x1234, 0x0F, .A = 0xF0, .memory_val = 0x45);
    CALL_INSTR_AND_ASSERT_REG_VAL(AND_ABS, A, 0x00);
}

TEST(and_absx_instr)
{
    setup_absx_test(0x1234, 0x0F, .A = 0xF0, .X = 0x0A);
    CALL_INSTR_AND_ASSERT_REG_VAL(AND_ABSX, A, 0x00);
}

TEST(and_absy_instr)
{
    setup_absy_test(0x1234, 0x0F, .A = 0xF0, .Y = 0x0A);
    CALL_INSTR_AND_ASSERT_REG_VAL(AND_ABSY, A, 0x00);
}

TEST(and_indx_instr)
{
    setup_indx_test(0x00, 0x0F, .X = 10, .A = 0xF0);
    CALL_INSTR_AND_ASSERT_REG_VAL(AND_INDX, A, 0);
}

TEST(and_indy_instr)
{
    setup_indy_test(0x00, 0x0F, .A = 0xF0, .Y = 10);
    CALL_INSTR_AND_ASSERT_REG_VAL(AND_INDY, A, 0);
}

TEST(clear_carry_flag)
{
    P = 0xFF;
    CALL_INSTR_AND_ASSERT_FLAG_VAL(CLC, CARRY_FLAG, 0);
}

TEST(clear_decimal_mode)
{
    P = 0xFF;
    CALL_INSTR_AND_ASSERT_FLAG_VAL(CLD, DECIMAL_MODE, 0);
}

TEST(clear_interrupt_disable)
{
    P = 0xFF;
    CALL_INSTR_AND_ASSERT_FLAG_VAL(CLI, INTERRUPT_DISABLE, 0);
}

TEST(clear_overflow_flag)
{
    P = 0xFF;
    CALL_INSTR_AND_ASSERT_FLAG_VAL(CLV, OVERFLOW_FLAG, 0);
}


TEST(decrement_x_instr)
{
    X = 70;
    CALL_INSTR_AND_ASSERT_REG_VAL(DEX, X, 69);
}

TEST(decrement_y_instr)
{
    Y = 70;
    CALL_INSTR_AND_ASSERT_REG_VAL(DEY, Y, 69);
}

TEST(eor_imm_instr)
{
    setup_imm_test(.A = 0xFF, .memory_val = 0xFF);
    CALL_INSTR_AND_ASSERT_REG_VAL(EOR_IMM, A, 0x00);
}

TEST(eor_zp_instr)
{
    setup_zp_test(0x00, 0xFF, .A = 0xFF, .memory_val = 0x80);
    CALL_INSTR_AND_ASSERT_REG_VAL(EOR_ZP, A, 0x00);
}

TEST(eor_zpx_instr)
{
    setup_zpx_test(0x80, 0xFF, .A = 0xFF, .X = 0xFF);
    CALL_INSTR_AND_ASSERT_REG_VAL(EOR_ZPX, A, 0x00);
}

TEST(eor_abs_instr)
{
    setup_abs_test(0x1234, 0xFF, .A = 0xFF);
    CALL_INSTR_AND_ASSERT_REG_VAL(EOR_ABS, A, 0);
}

TEST(eor_absx_instr)
{
    setup_absx_test(0x1234, 0xFF, .A = 0xFF, .X = 0x0A);
    CALL_INSTR_AND_ASSERT_REG_VAL(EOR_ABSX, A, 0);
}

TEST(eor_absy_instr)
{
    setup_absy_test(0x1234, 0xFF, .A = 0xFF, .Y = 0x0A);
    CALL_INSTR_AND_ASSERT_REG_VAL(EOR_ABSY, A, 0);
}

TEST(eor_indx_instr)
{
    setup_indx_test(0x00, 0xFF, .X = 10, .A = 0xFF);
    CALL_INSTR_AND_ASSERT_REG_VAL(EOR_INDX, A, 0x00);
}

TEST(eor_indy_instr)
{
    setup_indy_test(0x00, 0xFF, .Y = 10, .A = 0xFF);
    CALL_INSTR_AND_ASSERT_REG_VAL(EOR_INDY, A, 0x00);
}

TEST(increment_x_instr)
{
    X = 68;
    CALL_INSTR_AND_ASSERT_REG_VAL(INX, X, 69);
}

TEST(increment_y_instr)
{
    Y = 68;
    CALL_INSTR_AND_ASSERT_REG_VAL(INY, Y, 69);
}

TEST(load_imm_instrs)
{
    setup_imm_test(.memory_val = 0x45);
    CALL_INSTR_AND_ASSERT_REG_VAL(LDA_IMM, A, 69);
    CALL_INSTR_AND_ASSERT_REG_VAL(LDX_IMM, X, 69);
    CALL_INSTR_AND_ASSERT_REG_VAL(LDY_IMM, Y, 69);
}

TEST(load_zp_instrs)
{
    memset(MEMORY, 0x45, MEMORY_SIZE);
    PC = 0X00FF;
    MEMORY[0X00FF+0] = 0x00;
    MEMORY[0X00FF+1] = 0x00;
    MEMORY[0X00FF+2] = 0x00;
    MEMORY[0x00] = 42;
    CALL_INSTR_AND_ASSERT_REG_VAL(LDA_ZP, A, 42);
    CALL_INSTR_AND_ASSERT_REG_VAL(LDX_ZP, X, 42);
    CALL_INSTR_AND_ASSERT_REG_VAL(LDY_ZP, Y, 42);
}

TEST(load_zpx_instrs)
{
    memset(MEMORY, 0x80, MEMORY_SIZE);
    PC = 0X00FF;
    X = 0xFF;
    MEMORY[0x7F] = 42;
    CALL_INSTR_AND_ASSERT_REG_VAL(LDA_ZPX, A, 42);
    CALL_INSTR_AND_ASSERT_REG_VAL(LDY_ZPX, Y, 42);
}

TEST(load_zpy_instrs)
{
    memset(MEMORY, 0x80, MEMORY_SIZE);
    PC = 0X00FF;
    Y = 0xFF;
    MEMORY[0x7F] = 42;
    CALL_INSTR_AND_ASSERT_REG_VAL(LDX_ZPY, X, 42);
}

TEST(load_abs_instrs)
{
    memset(MEMORY, 0x80, MEMORY_SIZE);
    PC = 0X00FF;
    MEMORY[0X00FF+0] = 0x34;
    MEMORY[0X00FF+1] = 0x12;
    MEMORY[0X00FF+2] = 0x34;
    MEMORY[0X00FF+3] = 0x12;
    MEMORY[0X00FF+4] = 0x34;
    MEMORY[0X00FF+5] = 0x12;
    MEMORY[0x1234] = 0x45;
    CALL_INSTR_AND_ASSERT_REG_VAL(LDA_ABS, A, 69);
    CALL_INSTR_AND_ASSERT_REG_VAL(LDX_ABS, X, 69);
    CALL_INSTR_AND_ASSERT_REG_VAL(LDY_ABS, Y, 69);
}

TEST(load_absx_instrs)
{
    memset(MEMORY, 0x80, MEMORY_SIZE);
    PC = 0X00FF;
    X = 0x45;
    MEMORY[0X00FF+0] = 0x34;
    MEMORY[0X00FF+1] = 0x12;
    MEMORY[0X00FF+2] = 0x34;
    MEMORY[0X00FF+3] = 0x12;
    MEMORY[0X00FF+4] = 0x34;
    MEMORY[0X00FF+5] = 0x12;
    MEMORY[0x1234 + X] = 0x45;
    CALL_INSTR_AND_ASSERT_REG_VAL(LDA_ABSX, A, 69);
    CALL_INSTR_AND_ASSERT_REG_VAL(LDY_ABSX, Y, 69);
}

TEST(load_absy_instrs)
{
    memset(MEMORY, 0x80, MEMORY_SIZE);
    PC = 0X00FF;
    Y = 0x45;
    MEMORY[0X00FF+0] = 0x34;
    MEMORY[0X00FF+1] = 0x12;
    MEMORY[0X00FF+2] = 0x34;
    MEMORY[0X00FF+3] = 0x12;
    MEMORY[0X00FF+4] = 0x34;
    MEMORY[0X00FF+5] = 0x12;
    MEMORY[0x1234 + Y] = 0x45;
    CALL_INSTR_AND_ASSERT_REG_VAL(LDX_ABSY, X, 69);
}

TEST(load_indx_instr)
{
    memset(MEMORY, 0x80, MEMORY_SIZE);
    PC = 0x00FF;
    X = 10;
    MEMORY[PC] = 0x00;
    MEMORY[0X000A] = 0x34;
    MEMORY[0X000B] = 0x12;
    MEMORY[0x1234] = 69;
    CALL_INSTR_AND_ASSERT_REG_VAL(LDA_INDX, A, 69);
}

TEST(load_indy_instr)
{
    memset(MEMORY, 0x80, MEMORY_SIZE);
    PC = 0x00FF;
    Y = 10;
    MEMORY[PC] = 0x00;
    MEMORY[0x00] = 0x34;
    MEMORY[0x01] = 0x12;
    MEMORY[0x1234 + 10] = 69;
    CALL_INSTR_AND_ASSERT_REG_VAL(LDA_INDY, A, 69);
}

TEST(ora_imm_instr)
{
    setup_imm_test(.memory_val = 0x0F, .A = 0XF0);
    CALL_INSTR_AND_ASSERT_REG_VAL(ORA_IMM, A, 0xFF);
}

TEST(ora_zp_instr)
{
    setup_zp_test(0x00, 0x0F, .A = 0xF0);
    CALL_INSTR_AND_ASSERT_REG_VAL(ORA_ZP, A, 0xFF);
}

TEST(ora_zpx_instr)
{
    setup_zpx_test(0x00, 0x0F, .A = 0xF0, .X = 0xA);
    CALL_INSTR_AND_ASSERT_REG_VAL(ORA_ZPX, A, 0xFF);
}

TEST(ora_abs_instr)
{
    setup_abs_test(0x1234, 0x0F, .A = 0xF0);
    CALL_INSTR_AND_ASSERT_REG_VAL(ORA_ABS, A, 0xFF);
}

TEST(ora_absx_instr)
{
    setup_absx_test(0x1234, 0x0F, .A = 0xF0, .X = 0x0A);
    CALL_INSTR_AND_ASSERT_REG_VAL(ORA_ABSX, A, 0xFF);
}

TEST(ora_absy_instr)
{
    setup_absy_test(0x1234, 0x0F, .A = 0xF0, .Y = 0x0A);
    CALL_INSTR_AND_ASSERT_REG_VAL(ORA_ABSY, A, 0xFF);
}

TEST(ora_indx_instr)
{
    setup_indx_test(0x00, 0x0F, .X = 10, .A = 0xF0);
    CALL_INSTR_AND_ASSERT_REG_VAL(ORA_INDX, A, 0xFF);
}

TEST(ora_indy_instr)
{
    setup_indy_test(0x00, 0x0F, .Y = 10, .A = 0xF0);
    CALL_INSTR_AND_ASSERT_REG_VAL(ORA_INDY, A, 0xFF);
}

TEST(pha_instr)
{
    setup_test(.A = 0x45);
    CALL_INSTR_AND_ASSERT_MEM_VAL(PHA, 0x01FF, 0x45);
}

TEST(php_instr)
{
    P = 0x45;
    CALL_INSTR_AND_ASSERT_MEM_VAL(PHA, 0x01FF, 0x45);
}

TEST(pla_instr)
{
    setup_test(.A = 0x45, .memory_val = 0x69);
    CALL_INSTR_AND_ASSERT_REG_VAL(PLA, A, 0x69);
}

TEST(plp_instr)
{
    setup_test(.P = 0x45, .memory_val = 0x69);
    CALL_INSTR_AND_ASSERT_REG_VAL(PLP, P, 0x69);
}

TEST(sec_instr)
{
    setup_test();
    CALL_INSTR_AND_ASSERT_FLAG_VAL(SEC, CARRY_FLAG, 1);
}

TEST(sed_instr)
{
    setup_test();
    CALL_INSTR_AND_ASSERT_FLAG_VAL(SED, DECIMAL_MODE, 1);
}

TEST(sei_instr)
{
    setup_test();
    CALL_INSTR_AND_ASSERT_FLAG_VAL(SEI, INTERRUPT_DISABLE, 1);
}

TEST(transfer_a_to_x_instr)
{
    A = 45;
    CALL_INSTR_AND_ASSERT_REG_VAL(TAX, X, 45);
}

TEST(transfer_a_to_y_instr)
{
    A = 45;
    CALL_INSTR_AND_ASSERT_REG_VAL(TAY, Y, 45);
}

TEST(transfer_s_to_x_instr)
{
    S = 45;
    CALL_INSTR_AND_ASSERT_REG_VAL(TSX, X, 45);
}

TEST(transfer_x_to_a_instr)
{
    X = 45;
    CALL_INSTR_AND_ASSERT_REG_VAL(TXA, A, 45);
}

TEST(transfer_x_to_s_instr)
{
    X = 45;
    CALL_INSTR_AND_ASSERT_REG_VAL(TXS, S, 45);
}

TEST(transfer_y_to_a_instr)
{
    Y = 45;
    CALL_INSTR_AND_ASSERT_REG_VAL(TYA, A, 45);
}

void tests_prologue(void)
{
    SET_STACK();
    RESET_FLAGS();
}

void tests_run(void)
{
    for (test_fn const *t = __start_test_fns; t < __stop_test_fns; (*t++)());
}

void tests_epilogue(void)
{
    int total_tests = number_of_tests_passed + number_of_tests_failed;
    if (total_tests == number_of_tests_passed) {
        printf("\x1b[1;32mSUCCESS:\x1b[0m %d test(s) passed\n", total_tests);
    } else {
        printf("\x1b[1;32mPASSED:\x1b[0m %d test(s) passed\n", number_of_tests_passed);
        printf("\x1b[1;31mFAILED:\x1b[0m %d test(s) failed\n", number_of_tests_failed);
    }
}

int main(void)
{
    tests_prologue();
    tests_run();
    tests_epilogue();
    return 0;
}
