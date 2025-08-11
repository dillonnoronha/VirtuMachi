# VirtuMachi — Tiny Stack-Based VM in C (v1.1)

A minimal, resume-ready virtual machine that demonstrates a custom instruction set, a fetch–decode–execute loop, and a stack/register architecture. The repo consists of a single C file (`virtumachi.c`) plus this README.

**Created by:** Dillon Noronha — email **dnoronhawork@outlook.com** for reproduction or use permissions.

---

## 1) Architecture at a glance

- **Registers:** `R0..R7` (8 × 32-bit unsigned). Used for general purpose; the sample programs use `R0`..`R4` for loop vars/temps.
- **Stack:** Separate 32-bit value stack (`VM_STACK_SIZE`, default 1024 entries).
- **Memory:** Linear, byte-addressed (`VM_MEM_SIZE`, default 64 KiB) that holds bytecode.
- **Endianness for immediates:** Little-endian `u32`.
- **Execution:** Classic **fetch → decode → execute** loop with a `pc` (program counter) and basic error checks (stack bounds, division/mod by zero, pc range).

---

## 2) Instruction set (v1.1)

Same as v1.0 (stack/data ops, arithmetic, comparison, register load/store, jumps, PRINT, HALT).

---

## 3) Bytecode encoding

- **Opcode**: 1 byte
- **Operands** (if present):
  - `PUSHI` / `JMP` / `JZ` / `JNZ` → 4-byte `u32` (little-endian)
  - `LOADR` / `STORER` → 1-byte `u8` register index (0..7)

A tiny assembler in `virtumachi.c` builds bytecode with helpers like `emit_pushi`, `emit_op`, and jump placeholders + patching.

---

## 4) Build & run

### GCC/Clang (Linux/macOS/WSL)

```bash
gcc -std=c11 -O2 -Wall -Wextra -pedantic virtumachi.c -o virtumachi
./virtumachi --fib 10
./virtumachi --fact 6
./virtumachi --trace --fib 5
```

### MSVC (Developer Command Prompt)

```bat
cl /std:c11 /O2 virtumachi.c && virtumachi.exe --trace --fact 5
```

**Expected output (demo):**

```
VirtuMachi VM v1.1 — running Fibonacci demo (N=10)
0 1 1 2 3 5 8 13 21 34
```

---

## 5) Example program: Fibonacci (first N numbers)

The demo builds bytecode that computes and prints the first **N** Fibonacci numbers.

---

## 6) Example program: Factorial (N!)

The factorial demo computes `N!` iteratively and prints the result once:

```bash
./virtumachi --fact 6
# -> 720
```

---

## 7) Trace mode

Add `--trace` to print each step of the fetch–decode–execute loop:
```
[TRACE] pc=0 op=0x01(PUSHI) sp=0 top=0
[TRACE] pc=5 op=0x31(STORER) sp=1 top=0
...
```
Use this for teaching/demos or debugging your own bytecode.

---

## 8) Write your own programs

Use the assembler helpers (`emit_pushi`, `emit_op`, jump placeholders + `patch_u32`) to construct bytecode and then `vm_run()` it.

---

## 9) Extending VirtuMachi

Ideas: `CALL/RET`, memory load/store, bitwise ops, signed arithmetic/flags, disassembler, host syscalls.

---

## 10) License

MIT (see `LICENSE`).

**Created by:** Dillon Noronha — email **dnoronhawork@outlook.com** for reproduction or use permissions.
