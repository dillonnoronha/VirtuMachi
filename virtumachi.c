/*
 * VirtuMachi — a tiny stack-based Virtual Machine in C (v1.1)
 * ------------------------------------------------------------
 * New in v1.1:
 *  - --trace flag: prints PC/opcode/SP/top-of-stack every step
 *  - --fib N and --fact N demos (default: --fib 10)
 *
 * Build & Run
 *   gcc -std=c11 -O2 -Wall -Wextra -pedantic virtumachi.c -o virtumachi
 *   ./virtumachi --fib 10
 *   ./virtumachi --fact 6
 *   ./virtumachi --trace --fib 5
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define VM_NAME        "VirtuMachi VM v1.1"
#define VM_MEM_SIZE    65536u     /* bytes of code/data memory */
#define VM_STACK_SIZE  1024u      /* 32-bit value stack entries */
#define VM_NUM_REGS    8u         /* R0..R7 */

static int g_trace = 0;           /* --trace flag */

/* 8-bit opcodes. If an instruction has an operand, it's listed in the comment. */
typedef enum {
    OP_NOP      = 0x00,
    OP_PUSHI    = 0x01, /* u32 imm           -> push imm */
    OP_POP      = 0x02, /*                   -> pop */
    OP_DUP      = 0x03, /*                   -> dup top */
    OP_SWAP     = 0x04, /*                   -> swap top two */

    OP_ADD      = 0x10, /* a b -> (a+b) */
    OP_SUB      = 0x11, /* a b -> (a-b) */
    OP_MUL      = 0x12, /* a b -> (a*b) */
    OP_DIV      = 0x13, /* a b -> (a/b) */
    OP_MOD      = 0x14, /* a b -> (a%b) */

    OP_LT       = 0x20, /* a b -> (a<b) */
    OP_GT       = 0x21, /* a b -> (a>b) */
    OP_EQ       = 0x22, /* a b -> (a==b) */

    OP_LOADR    = 0x30, /* u8 reg -> push R[reg] */
    OP_STORER   = 0x31, /* u8 reg -> R[reg] = pop */

    OP_JMP      = 0x40, /* u32 addr -> pc = addr */
    OP_JZ       = 0x41, /* u32 addr -> if(pop()==0) pc=addr */
    OP_JNZ      = 0x42, /* u32 addr -> if(pop()!=0) pc=addr */

    OP_PRINT    = 0x50, /* pop and print value (as signed) */

    OP_HALT     = 0xFF
} Opcode;

typedef struct {
    uint32_t pc;                 /* program counter (byte index into memory) */
    uint32_t sp;                 /* stack pointer (entries used) */
    uint32_t regs[VM_NUM_REGS];  /* general-purpose registers */
    uint8_t  mem[VM_MEM_SIZE];   /* byte-addressable memory */
    uint32_t stack[VM_STACK_SIZE];
    int halted;
} VM;

/* ---- Utility: stack ops ---- */
static inline void vm_push(VM *vm, uint32_t v) {
    if (vm->sp >= VM_STACK_SIZE) {
        fprintf(stderr, "[VirtuMachi] Stack overflow\n");
        exit(1);
    }
    vm->stack[vm->sp++] = v;
}

static inline uint32_t vm_pop(VM *vm) {
    if (vm->sp == 0) {
        fprintf(stderr, "[VirtuMachi] Stack underflow\n");
        exit(1);
    }
    return vm->stack[--vm->sp];
}

/* ---- Utility: memory fetch ---- */
static inline uint8_t fetch_u8(VM *vm) {
    if (vm->pc >= VM_MEM_SIZE) {
        fprintf(stderr, "[VirtuMachi] PC out of range\n");
        exit(1);
    }
    return vm->mem[vm->pc++];
}

static inline uint32_t fetch_u32(VM *vm) {
    uint32_t b0 = fetch_u8(vm);
    uint32_t b1 = fetch_u8(vm);
    uint32_t b2 = fetch_u8(vm);
    uint32_t b3 = fetch_u8(vm);
    return (b0) | (b1 << 8) | (b2 << 16) | (b3 << 24);
}

static const char* op_name(uint8_t op) {
    switch (op) {
        case OP_NOP: return "NOP";
        case OP_PUSHI: return "PUSHI";
        case OP_POP: return "POP";
        case OP_DUP: return "DUP";
        case OP_SWAP: return "SWAP";
        case OP_ADD: return "ADD";
        case OP_SUB: return "SUB";
        case OP_MUL: return "MUL";
        case OP_DIV: return "DIV";
        case OP_MOD: return "MOD";
        case OP_LT: return "LT";
        case OP_GT: return "GT";
        case OP_EQ: return "EQ";
        case OP_LOADR: return "LOADR";
        case OP_STORER: return "STORER";
        case OP_JMP: return "JMP";
        case OP_JZ: return "JZ";
        case OP_JNZ: return "JNZ";
        case OP_PRINT: return "PRINT";
        case OP_HALT: return "HALT";
        default: return "???";
    }
}

/* ---- VM init/load ---- */
static void vm_init(VM *vm) {
    memset(vm, 0, sizeof(*vm));
}

static void vm_load_program(VM *vm, const uint8_t *code, size_t len) {
    if (len > VM_MEM_SIZE) {
        fprintf(stderr, "[VirtuMachi] Program too large\n");
        exit(1);
    }
    memcpy(vm->mem, code, len);
    vm->pc = 0;
}

/* ---- Execute loop ---- */
static void vm_run(VM *vm) {
    while (!vm->halted) {
        uint32_t cur_pc = vm->pc;
        uint8_t op = fetch_u8(vm);
        if (g_trace) {
            uint32_t top = (vm->sp > 0) ? vm->stack[vm->sp-1] : 0;
            printf("[TRACE] pc=%u op=0x%02X(%s) sp=%u top=%u\n", cur_pc, op, op_name(op), vm->sp, top);
        }
        switch (op) {
            case OP_NOP: break;
            case OP_PUSHI: {
                uint32_t v = fetch_u32(vm);
                vm_push(vm, v);
            } break;
            case OP_POP: (void)vm_pop(vm); break;
            case OP_DUP: {
                uint32_t v = vm_pop(vm);
                vm_push(vm, v);
                vm_push(vm, v);
            } break;
            case OP_SWAP: {
                uint32_t a = vm_pop(vm), b = vm_pop(vm);
                vm_push(vm, a);
                vm_push(vm, b);
            } break;

            case OP_ADD: {
                uint32_t b = vm_pop(vm), a = vm_pop(vm);
                vm_push(vm, a + b);
            } break;
            case OP_SUB: {
                uint32_t b = vm_pop(vm), a = vm_pop(vm);
                vm_push(vm, a - b);
            } break;
            case OP_MUL: {
                uint32_t b = vm_pop(vm), a = vm_pop(vm);
                vm_push(vm, a * b);
            } break;
            case OP_DIV: {
                uint32_t b = vm_pop(vm), a = vm_pop(vm);
                if (b == 0) { fprintf(stderr, "[VirtuMachi] Division by zero\n"); exit(1);} 
                vm_push(vm, a / b);
            } break;
            case OP_MOD: {
                uint32_t b = vm_pop(vm), a = vm_pop(vm);
                if (b == 0) { fprintf(stderr, "[VirtuMachi] Mod by zero\n"); exit(1);} 
                vm_push(vm, a % b);
            } break;

            case OP_LT: {
                uint32_t b = vm_pop(vm), a = vm_pop(vm);
                vm_push(vm, (a < b) ? 1u : 0u);
            } break;
            case OP_GT: {
                uint32_t b = vm_pop(vm), a = vm_pop(vm);
                vm_push(vm, (a > b) ? 1u : 0u);
            } break;
            case OP_EQ: {
                uint32_t b = vm_pop(vm), a = vm_pop(vm);
                vm_push(vm, (a == b) ? 1u : 0u);
            } break;

            case OP_LOADR: {
                uint8_t r = fetch_u8(vm);
                assert(r < VM_NUM_REGS);
                vm_push(vm, vm->regs[r]);
            } break;
            case OP_STORER: {
                uint8_t r = fetch_u8(vm);
                assert(r < VM_NUM_REGS);
                vm->regs[r] = vm_pop(vm);
            } break;

            case OP_JMP: {
                uint32_t addr = fetch_u32(vm);
                vm->pc = addr;
            } break;
            case OP_JZ: {
                uint32_t addr = fetch_u32(vm);
                uint32_t cond = vm_pop(vm);
                if (cond == 0) vm->pc = addr;
            } break;
            case OP_JNZ: {
                uint32_t addr = fetch_u32(vm);
                uint32_t cond = vm_pop(vm);
                if (cond != 0) vm->pc = addr;
            } break;

            case OP_PRINT: {
                int32_t v = (int32_t)vm_pop(vm);
                printf("%d ", v);
            } break;

            case OP_HALT:
                vm->halted = 1;
                break;

            default:
                fprintf(stderr, "[VirtuMachi] Unknown opcode 0x%02X at pc=%u\n", op, vm->pc-1);
                exit(1);
        }
    }
}

/* ---- Simple bytecode builder (tiny assembler helpers) ---- */
#define PROG_MAX 4096
static uint8_t PROG[PROG_MAX];
static size_t  P = 0;

static void emit_u8(uint8_t b){ if (P >= PROG_MAX) {fprintf(stderr,"prog overflow\n"); exit(1);} PROG[P++] = b; }
static void emit_u32(uint32_t v){ emit_u8((uint8_t)(v & 0xFF)); emit_u8((uint8_t)((v>>8)&0xFF)); emit_u8((uint8_t)((v>>16)&0xFF)); emit_u8((uint8_t)((v>>24)&0xFF)); }

static void emit_op(uint8_t op){ emit_u8(op); }
static void emit_pushi(uint32_t v){ emit_op(OP_PUSHI); emit_u32(v); }
static void emit_loadr(uint8_t r){ emit_op(OP_LOADR); emit_u8(r); }
static void emit_storer(uint8_t r){ emit_op(OP_STORER); emit_u8(r); }
static size_t emit_jmp_placeholder(uint8_t op){ emit_op(op); size_t at = P; emit_u32(0); return at; }
static void patch_u32(size_t at, uint32_t value){ PROG[at+0] = (uint8_t)(value & 0xFF); PROG[at+1] = (uint8_t)((value>>8)&0xFF); PROG[at+2] = (uint8_t)((value>>16)&0xFF); PROG[at+3] = (uint8_t)((value>>24)&0xFF); }

/* Register indices */
enum { R0=0, R1, R2, R3, R4, R5, R6, R7 };

/* Fibonacci demo: prints first N numbers. */
static size_t build_fib_program(uint32_t N) {
    P = 0;
    /* a=0 (R0), b=1 (R1), i=0 (R3), n=N (R4) */
    emit_pushi(0); emit_storer(R0);
    emit_pushi(1); emit_storer(R1);
    emit_pushi(0); emit_storer(R3);
    emit_pushi(N); emit_storer(R4);

    /* loop_start: if (i < n) continue else jump done */
    uint32_t loop_start = (uint32_t)P;
    emit_loadr(R3);            /* push i */
    emit_loadr(R4);            /* push n */
    emit_op(OP_LT);            /* i < n ? */
    size_t jz_to_done = emit_jmp_placeholder(OP_JZ); /* if false -> done */

    /* print a */
    emit_loadr(R0);
    emit_op(OP_PRINT);

    /* t = a + b  (R2) */
    emit_loadr(R0);
    emit_loadr(R1);
    emit_op(OP_ADD);
    emit_storer(R2);

    /* a = b */
    emit_loadr(R1);
    emit_storer(R0);

    /* b = t */
    emit_loadr(R2);
    emit_storer(R1);

    /* i = i + 1 */
    emit_loadr(R3);
    emit_pushi(1);
    emit_op(OP_ADD);
    emit_storer(R3);

    /* jump loop_start */
    size_t jmp_back = emit_jmp_placeholder(OP_JMP);

    /* done: */
    uint32_t done = (uint32_t)P;
    emit_op(OP_HALT);

    /* Patch jump targets */
    patch_u32(jz_to_done, done);
    patch_u32(jmp_back, loop_start);

    return P; /* program length */
}

/* Factorial demo: computes N! and prints it once. */
static size_t build_fact_program(uint32_t N) {
    P = 0;
    /* res=1 (R0), i=2 (R3), n=N (R4) */
    emit_pushi(1); emit_storer(R0);   /* res */
    emit_pushi(2); emit_storer(R3);   /* i */
    emit_pushi(N); emit_storer(R4);   /* n */

    uint32_t loop = (uint32_t)P;
    /* if (i <= n) continue else done */
    emit_loadr(R4); /* n */
    emit_loadr(R3); /* i */
    emit_op(OP_LT); /* n < i ? */
    size_t jnz_done = emit_jmp_placeholder(OP_JNZ); /* if (n<i) -> done */

    /* res = res * i */
    emit_loadr(R0);
    emit_loadr(R3);
    emit_op(OP_MUL);
    emit_storer(R0);

    /* i = i + 1 */
    emit_loadr(R3);
    emit_pushi(1);
    emit_op(OP_ADD);
    emit_storer(R3);

    /* jump loop */
    size_t jmp_back = emit_jmp_placeholder(OP_JMP);

    /* done: print res; halt */
    uint32_t done = (uint32_t)P;
    emit_loadr(R0);
    emit_op(OP_PRINT);
    emit_op(OP_HALT);

    patch_u32(jnz_done, done);
    patch_u32(jmp_back, loop);

    return P;
}

static void usage(const char* argv0) {
    printf("Usage: %s [--trace] [--fib N | --fact N]\n", argv0);
    printf("  --trace     Enable instruction trace\n");
    printf("  --fib N     Run Fibonacci demo for N numbers (default)\n");
    printf("  --fact N    Run Factorial demo for N\n");
}

int main(int argc, char** argv) {
    uint32_t run_fib = 1;
    uint32_t n = 10; /* default */
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--trace") == 0) {
            g_trace = 1;
        } else if (strcmp(argv[i], "--fib") == 0) {
            run_fib = 1;
            if (i+1 < argc) { n = (uint32_t)strtoul(argv[++i], NULL, 10); }
        } else if (strcmp(argv[i], "--fact") == 0) {
            run_fib = 0;
            if (i+1 < argc) { n = (uint32_t)strtoul(argv[++i], NULL, 10); }
        } else {
            usage(argv[0]);
            return 1;
        }
    }

    printf("%s — running %s demo (N=%u)%s\n",
           VM_NAME, run_fib ? "Fibonacci" : "Factorial", n, g_trace ? " [trace]" : "");

    VM vm; vm_init(&vm);
    size_t prog_len = run_fib ? build_fib_program(n) : build_fact_program(n);
    vm_load_program(&vm, PROG, prog_len);
    vm_run(&vm);
    printf("\n");
    return 0;
}
