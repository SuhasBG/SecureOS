// SecureOS-64 Kernel - Main Entry Point
// x86-64 kernel initialization and core functionality

#include "kernel.h"
#include "types.h"

// Kernel version
#define KERNEL_VERSION "1.0.0-prototype"
#define KERNEL_NAME "SecureOS-64"

// Kernel information structure
struct kernel_info {
    uint32_t magic;
    uint32_t version;
    uint64_t timestamp;
    char name[64];
} kernel_info = {
    .magic = 0xDEADBEEF,
    .version = 0x010000,
    .timestamp = 0,
    .name = KERNEL_NAME " v" KERNEL_VERSION
};

// Forward declarations
void serial_init(void);
void serial_write(const char *str);
void gdt_init(void);
void idt_init(void);
void memory_init(void);
void scheduler_init(void);
void interrupts_enable(void);

// Kernel bootstrap
void kernel_main(void) {
    // Initialize core subsystems in order
    
    // 1. Setup serial port for debugging output
    serial_init();
    serial_write("[KERNEL] SecureOS-64 Kernel Starting...\n");
    serial_write("[KERNEL] Version: " KERNEL_VERSION "\n");
    
    // 2. Setup CPU structures
    serial_write("[KERNEL] Initializing GDT...\n");
    gdt_init();
    serial_write("[KERNEL] GDT initialized\n");
    
    serial_write("[KERNEL] Initializing IDT...\n");
    idt_init();
    serial_write("[KERNEL] IDT initialized\n");
    
    // 3. Setup memory management
    serial_write("[KERNEL] Initializing memory management...\n");
    memory_init();
    serial_write("[KERNEL] Memory initialized\n");
    
    // 4. Initialize scheduler
    serial_write("[KERNEL] Initializing scheduler...\n");
    scheduler_init();
    serial_write("[KERNEL] Scheduler initialized\n");
    
    // 5. Enable interrupts
    serial_write("[KERNEL] Enabling interrupts...\n");
    interrupts_enable();
    serial_write("[KERNEL] Interrupts enabled\n");
    
    // 6. Kernel fully initialized
    serial_write("[KERNEL] SecureOS-64 kernel fully initialized\n");
    serial_write("[KERNEL] System ready for user processes\n");
    
    // Kernel main loop - handle interrupts and system calls
    while (1) {
        asm("hlt");  // Wait for interrupt
    }
}

// ============================================================================
// GDT (Global Descriptor Table) Implementation
// ============================================================================

#define GDT_SIZE 256

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_mid;
    uint8_t access;
    uint8_t granularity;
    uint8_t base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static struct gdt_entry gdt[GDT_SIZE];
static struct gdt_ptr gdt_ptr;

static void gdt_set_entry(int num, uint64_t base, uint64_t limit,
                         uint8_t access, uint8_t gran) {
    gdt[num].limit_low = limit & 0xFFFF;
    gdt[num].base_low = base & 0xFFFF;
    gdt[num].base_mid = (base >> 16) & 0xFF;
    gdt[num].access = access;
    gdt[num].granularity = (limit >> 16) & 0x0F;
    gdt[num].granularity |= gran & 0xF0;
    gdt[num].base_high = (base >> 24) & 0xFF;
}

static void load_gdt(void) {
    gdt_ptr.limit = (sizeof(struct gdt_entry) * GDT_SIZE) - 1;
    gdt_ptr.base = (uint64_t)&gdt;
    
    asm volatile("lgdt %0" : : "m"(gdt_ptr));
}

void gdt_init(void) {
    // Null descriptor (required)
    gdt_set_entry(0, 0, 0, 0, 0);
    
    // Kernel code segment (64-bit)
    // Access: Present(1) DPL(0) Type(Code) Conforming(0) Readable(1)
    gdt_set_entry(1, 0, 0xFFFFFFFF, 0x9A, 0xA0);
    
    // Kernel data segment (64-bit)
    // Access: Present(1) DPL(0) Type(Data) Direction(0) Writable(1)
    gdt_set_entry(2, 0, 0xFFFFFFFF, 0x92, 0xA0);
    
    // User code segment (64-bit)
    gdt_set_entry(3, 0, 0xFFFFFFFF, 0xFA, 0xA0);
    
    // User data segment (64-bit)
    gdt_set_entry(4, 0, 0xFFFFFFFF, 0xF2, 0xA0);
    
    // Load GDT into GDTR
    load_gdt();
}

// ============================================================================
// IDT (Interrupt Descriptor Table) Implementation
// ============================================================================

#define IDT_SIZE 256

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static struct idt_entry idt[IDT_SIZE];
static struct idt_ptr idt_ptr;

// Default exception handlers (stubs for now)
extern void isr_0(void);   // Division by zero
extern void isr_1(void);   // Debug exception
extern void isr_8(void);   // Double fault
extern void isr_14(void);  // Page fault

static void idt_set_entry(int num, uint64_t base, uint16_t selector,
                         uint8_t type) {
    idt[num].offset_low = base & 0xFFFF;
    idt[num].selector = selector;
    idt[num].ist = 0;
    idt[num].type_attr = type;
    idt[num].offset_mid = (base >> 16) & 0xFFFF;
    idt[num].offset_high = (base >> 32) & 0xFFFFFFFF;
    idt[num].reserved = 0;
}

static void load_idt(void) {
    idt_ptr.limit = (sizeof(struct idt_entry) * IDT_SIZE) - 1;
    idt_ptr.base = (uint64_t)&idt;
    
    asm volatile("lidt %0" : : "m"(idt_ptr));
}

void idt_init(void) {
    // Clear all IDT entries
    for (int i = 0; i < IDT_SIZE; i++) {
        idt[i].offset_low = 0;
        idt[i].selector = 0;
        idt[i].ist = 0;
        idt[i].type_attr = 0;
        idt[i].offset_mid = 0;
        idt[i].offset_high = 0;
        idt[i].reserved = 0;
    }
    
    // Set up exception handlers
    // Type: Present(1) DPL(0) Type(InterruptGate=0xE)
    idt_set_entry(0, (uint64_t)isr_0, 0x08, 0x8E);
    idt_set_entry(1, (uint64_t)isr_1, 0x08, 0x8E);
    idt_set_entry(8, (uint64_t)isr_8, 0x08, 0x8E);
    idt_set_entry(14, (uint64_t)isr_14, 0x08, 0x8E);
    
    // Load IDT
    load_idt();
}

// ============================================================================
// Memory Management Stub
// ============================================================================

void memory_init(void) {
    // Initialize physical memory manager
    // Initialize virtual memory manager
    // Setup heap allocator
    // For prototype: simple stub implementation
}

// ============================================================================
// Scheduler Stub
// ============================================================================

void scheduler_init(void) {
    // Initialize process structures
    // Initialize thread management
    // Setup scheduler queue
    // For prototype: simple stub implementation
}

// ============================================================================
// Interrupts Control
// ============================================================================

void interrupts_enable(void) {
    asm volatile("sti");  // Set interrupt flag
}

void interrupts_disable(void) {
    asm volatile("cli");  // Clear interrupt flag
}

// ============================================================================
// Serial Port I/O (for debugging)
// ============================================================================

#define SERIAL_PORT 0x3F8  // COM1 port

void serial_init(void) {
    // Set baud rate (115200)
    // Set data bits (8)
    // Set stop bits (1)
    // Set parity (none)
    
    // Disable all interrupts
    asm volatile("outb %0, %1" : : "a"((uint8_t)0), "d"((uint16_t)(SERIAL_PORT + 1)));
    
    // Enable DLAB (set baud rate divisor)
    asm volatile("outb %0, %1" : : "a"((uint8_t)0x80), "d"((uint16_t)(SERIAL_PORT + 3)));
    
    // Set divisor to 1 (115200 baud)
    asm volatile("outb %0, %1" : : "a"((uint8_t)0x01), "d"((uint16_t)(SERIAL_PORT + 0)));
    asm volatile("outb %0, %1" : : "a"((uint8_t)0x00), "d"((uint16_t)(SERIAL_PORT + 1)));
    
    // Disable DLAB, set 8N1
    asm volatile("outb %0, %1" : : "a"((uint8_t)0x03), "d"((uint16_t)(SERIAL_PORT + 3)));
    
    // Enable FIFO
    asm volatile("outb %0, %1" : : "a"((uint8_t)0xC7), "d"((uint16_t)(SERIAL_PORT + 2)));
    
    // Set RTS/DTR
    asm volatile("outb %0, %1" : : "a"((uint8_t)0x0B), "d"((uint16_t)(SERIAL_PORT + 4)));
}

static int serial_transmit_empty(void) {
    uint8_t status;
    asm volatile("inb %1, %0" : "=a"(status) : "d"((uint16_t)(SERIAL_PORT + 5)));
    return status & 0x20;
}

static void serial_putchar(char c) {
    while (!serial_transmit_empty());
    asm volatile("outb %0, %1" : : "a"((uint8_t)c), "d"((uint16_t)(SERIAL_PORT)));
}

void serial_write(const char *str) {
    while (*str) {
        if (*str == '\n') {
            serial_putchar('\r');
        }
        serial_putchar(*str++);
    }
}

// ============================================================================
// Panic and System Functions
// ============================================================================

void kernel_panic(const char *message) {
    interrupts_disable();
    serial_write("[PANIC] ");
    serial_write(message);
    serial_write("\n");
    serial_write("[PANIC] System halted\n");
    
    while (1) {
        asm volatile("hlt");
    }
}

void kernel_log(const char *level, const char *message) {
    serial_write("[");
    serial_write(level);
    serial_write("] ");
    serial_write(message);
    serial_write("\n");
}
