// SecureOS-64 Kernel Header
// Core kernel definitions and macros

#ifndef KERNEL_H
#define KERNEL_H

#include "types.h"

// ============================================================================
// Kernel Macros
// ============================================================================

#define KERNEL_CODE_SEL 0x08
#define KERNEL_DATA_SEL 0x10
#define USER_CODE_SEL 0x18
#define USER_DATA_SEL 0x20

// Memory layout
#define KERNEL_BASE 0xFFFFFF8000000000UL
#define KERNEL_SPACE_START 0xFFFF800000000000UL
#define USER_SPACE_START 0x0000000000000000UL
#define USER_SPACE_END 0x00007FFFFFFFFFFFUL

// Page sizes
#define PAGE_SIZE 4096
#define PAGE_SIZE_2M (2 * 1024 * 1024)
#define PAGE_SIZE_1G (1024 * 1024 * 1024)

// ============================================================================
// Inline Functions
// ============================================================================

// Read from port
static inline uint8_t inb(uint16_t port) {
    uint8_t result;
    asm volatile("inb %1, %0" : "=a"(result) : "d"(port));
    return result;
}

// Write to port
static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "d"(port));
}

// Read word from port
static inline uint16_t inw(uint16_t port) {
    uint16_t result;
    asm volatile("inw %1, %0" : "=a"(result) : "d"(port));
    return result;
}

// Write word to port
static inline void outw(uint16_t port, uint16_t value) {
    asm volatile("outw %0, %1" : : "a"(value), "d"(port));
}

// Read double word from port
static inline uint32_t inl(uint16_t port) {
    uint32_t result;
    asm volatile("inl %1, %0" : "=a"(result) : "d"(port));
    return result;
}

// Write double word to port
static inline void outl(uint16_t port, uint32_t value) {
    asm volatile("outl %0, %1" : : "a"(value), "d"(port));
}

// Control register access
static inline uint64_t read_cr0(void) {
    uint64_t val;
    asm volatile("movq %%cr0, %0" : "=r"(val));
    return val;
}

static inline void write_cr0(uint64_t val) {
    asm volatile("movq %0, %%cr0" : : "r"(val));
}

static inline uint64_t read_cr3(void) {
    uint64_t val;
    asm volatile("movq %%cr3, %0" : "=r"(val));
    return val;
}

static inline void write_cr3(uint64_t val) {
    asm volatile("movq %0, %%cr3" : : "r"(val));
}

static inline uint64_t read_cr4(void) {
    uint64_t val;
    asm volatile("movq %%cr4, %0" : "=r"(val));
    return val;
}

static inline void write_cr4(uint64_t val) {
    asm volatile("movq %0, %%cr4" : : "r"(val));
}

// MSR access
static inline uint64_t read_msr(uint32_t msr) {
    uint32_t low, high;
    asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
    return ((uint64_t)high << 32) | low;
}

static inline void write_msr(uint32_t msr, uint64_t value) {
    uint32_t low = value & 0xFFFFFFFF;
    uint32_t high = (value >> 32) & 0xFFFFFFFF;
    asm volatile("wrmsr" : : "a"(low), "d"(high), "c"(msr));
}

// CPUID instruction
static inline void cpuid(uint32_t code, uint32_t *a, uint32_t *d) {
    asm volatile("cpuid" : "=a"(*a), "=d"(*d) : "0"(code) : "rbx", "rcx");
}

// Memory barrier
static inline void mfence(void) {
    asm volatile("mfence");
}

// ============================================================================
// Function Declarations
// ============================================================================

void kernel_main(void);
void kernel_panic(const char *message);
void kernel_log(const char *level, const char *message);
void serial_write(const char *str);
void interrupts_enable(void);
void interrupts_disable(void);

#endif // KERNEL_H
