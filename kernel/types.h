// SecureOS-64 Type Definitions
// Standard types and data structures

#ifndef TYPES_H
#define TYPES_H

// ============================================================================
// Standard Integer Types
// ============================================================================

typedef unsigned char uint8_t;
typedef signed char int8_t;
typedef unsigned short uint16_t;
typedef signed short int16_t;
typedef unsigned int uint32_t;
typedef signed int int32_t;
typedef unsigned long long uint64_t;
typedef signed long long int64_t;

// Additional types
typedef uint8_t bool;
typedef unsigned long size_t;
typedef signed long ssize_t;
typedef unsigned long uintptr_t;
typedef signed long intptr_t;

// Boolean constants
#define true 1
#define false 0
#define TRUE 1
#define FALSE 0

// NULL pointer
#define NULL ((void *)0)

// ============================================================================
// Standard Constants
// ============================================================================

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ARRAY_SIZE(x) (sizeof(x) / sizeof(x[0]))

// ============================================================================
// CPU Context/Register Structure
// ============================================================================

struct cpu_context {
    // General purpose registers
    uint64_t rax;
    uint64_t rbx;
    uint64_t rcx;
    uint64_t rdx;
    uint64_t rsi;
    uint64_t rdi;
    uint64_t rbp;
    uint64_t rsp;
    
    // Extended registers
    uint64_t r8;
    uint64_t r9;
    uint64_t r10;
    uint64_t r11;
    uint64_t r12;
    uint64_t r13;
    uint64_t r14;
    uint64_t r15;
    
    // Control/status registers
    uint64_t rip;
    uint64_t rflags;
    uint64_t cr2;
    uint64_t cr3;
    
    // Segment registers
    uint16_t cs;
    uint16_t ds;
    uint16_t ss;
    uint16_t es;
    uint16_t fs;
    uint16_t gs;
    
    // Error code
    uint64_t error_code;
    
    // Interrupt number
    uint64_t int_num;
} __attribute__((packed));

// ============================================================================
// Process/Thread Structures
// ============================================================================

#define MAX_PROCESSES 256
#define MAX_THREADS 1024

enum process_state {
    PROC_CREATED,
    PROC_READY,
    PROC_RUNNING,
    PROC_BLOCKED,
    PROC_TERMINATED
};

struct process {
    uint32_t pid;
    uint32_t uid;
    uint32_t gid;
    enum process_state state;
    
    // Memory
    uint64_t page_table;
    uint64_t heap_start;
    uint64_t heap_end;
    uint64_t stack_start;
    
    // Scheduling
    uint32_t priority;
    uint32_t quantum;
    uint64_t total_time;
    
    // File descriptors
    int fd_table[256];
    
    // Process list
    struct process *next;
    struct process *prev;
};

// ============================================================================
// Memory Management Structures
// ============================================================================

#define BUDDY_ORDERS 20  // Support pages up to 2^20

struct buddy_pool {
    uint64_t free_list[BUDDY_ORDERS];
    uint32_t total_pages;
    uint32_t free_pages;
};

// ============================================================================
// File System Structures
// ============================================================================

#define MAX_FILENAME 256
#define MAX_FILES 1000

enum file_type {
    FILE_TYPE_REGULAR,
    FILE_TYPE_DIRECTORY,
    FILE_TYPE_SYMLINK,
    FILE_TYPE_BLOCK,
    FILE_TYPE_CHAR
};

struct inode {
    uint32_t ino;
    enum file_type type;
    uint32_t uid;
    uint32_t gid;
    uint32_t permissions;
    uint64_t size;
    uint64_t created;
    uint64_t modified;
    uint32_t link_count;
    uint32_t block_count;
};

struct directory_entry {
    uint32_t ino;
    char name[MAX_FILENAME];
    uint32_t type;
} __attribute__((packed));

// ============================================================================
// Interrupt Context (pushed by exception handlers)
// ============================================================================

struct interrupt_context {
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;
    uint64_t rbp;
    
    uint64_t int_num;
    uint64_t error_code;
    
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
} __attribute__((packed));

#endif // TYPES_H
