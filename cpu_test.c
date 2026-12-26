#include <stdio.h>
#include <string.h>
#include "cpu.c"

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

#define INSTR_CALL_AND_ASSERT_REG_VAL(INSTR, REG, EXPECTED_VALUE) \
    do { \
        INSTR(); \
        if (REG != EXPECTED_VALUE) { \
            fprintf(stderr, "\x1b[1;31mFAILED:(%s)\x1b[0m expected reg %s to have %u but instead has %u\n", \
                    #INSTR, #REG, EXPECTED_VALUE, REG); \
            number_of_tests_failed++; \
        } else { number_of_tests_passed++; } \
    } while(0)

void test_load_imm_instrs()
{
    memset(MEMORY, 0x45, MEMORY_SIZE);
    PC = 0X00FF;
    INSTR_CALL_AND_ASSERT_REG_VAL(LDA_IMM, A, 69);
}

void tests_prologue()
{
    RESET_FLAGS();
}

void tests_epilogue()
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

    test_load_imm_instrs();

    tests_epilogue();
    return 0;
}
