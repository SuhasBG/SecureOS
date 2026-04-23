# SecureOS-64 Architecture Guide

## Detailed System Architecture Documentation

This document provides an in-depth explanation of SecureOS-64's architecture, design decisions, and implementation details.

---

## Table of Contents

1. [System Overview](#system-overview)
2. [Memory Architecture](#memory-architecture)
3. [CPU Architecture](#cpu-architecture)
4. [Boot Process](#boot-process)
5. [Kernel Subsystems](#kernel-subsystems)
6. [Process Management](#process-management)
7. [Interrupt and Exception Handling](#interrupt-and-exception-handling)
8. [Security Architecture](#security-architecture)
9. [I/O Architecture](#io-architecture)
10. [Design Decisions](#design-decisions)

---

## System Overview

### High-Level Architecture

```
┌────────────────────────────────────────────────────────┐
│                    USER SPACE                           │
│  ┌──────────────┬──────────────┬──────────────┐        │
│  │   Process 1  │   Process 2  │   Process N  │        │
│  │              │              │              │        │
│  │ User Code    │ User Code    │ User Code    │        │
│  │ User Stack   │ User Stack   │ User Stack   │        │
│  │ User Heap    │ User Heap    │ User Heap    │        │
│  └──────────────┴──────────────┴──────────────┘        │
│                                                         │
├─────────────── System Call Interface ──────────────────┤
│                                                         │
│                    KERNEL SPACE                         │
│  ┌────────────────────────────────────────────────┐    │
│  │  Bootloader → CPU Initialization               │    │
│  │  ↓                                              │    │
│  │  GDT/IDT Setup                                 │    │
│  │  ↓                                              │    │
│  │  Memory Manager (Paging, Allocation)           │    │
│  │  ↓                                              │    │
│  │  Process Manager (Scheduler, Context Switch)   │    │
│  │  ↓                                              │    │
│  │  Interrupt Handler (Exceptions, IRQs)          │    │
│  │  ↓                                              │    │
│  │  Device Drivers (Serial, Keyboard, Disk)       │    │
│  │  ↓                                              │    │
│  │  Filesystem (Inode, Block Management)          │    │
│  │  ↓                                              │    │
│  │  Security Module (Auth, Permissions)           │    │
│  └────────────────────────────────────────────────┘    │
│                                                         │
├───────────── Hardware Abstraction Layer ───────────────┤
│                                                         │
│  ┌──────────────┬──────────────┬──────────────┐       │
│  │     CPU      │   Memory     │   Devices    │       │
│  │              │              │              │       │
│  │ Registers    │ Cache        │ Disk         │       │
│  │ Control Regs │ RAM          │ Keyboard     │       │
│  │ IDT/GDT      │ Page Tables  │ Serial Port  │       │
│  └──────────────┴──────────────┴──────────────┘       │
└────────────────────────────────────────────────────────┘
```

---

## Memory Architecture

### Virtual Address Space Layout (x86-64)

```
Address Range              Purpose              Size
──────────────────────────────────────────────────────
0x0000000000000000         User Space Start     
0x0000000000001000         (Unmapped - NULL)    1 Page
0x0000000000002000         User Code            Variable
0x...                      User Data            Variable
0x...                      User Heap            Variable (grows up)
0x...                      User Stack           Variable (grows down)
0x00007FFFFFFFFFFF         User Space End       127 TB
──────────────────────────────────────────────────────
(Canonical Hole - 256 TB unmapped region)
──────────────────────────────────────────────────────
0xFFFF800000000000         Kernel Space Start   
0xFFFF800000000000         Direct Map           1 GB (kernel RAM)
0xFFFF800040000000         I/O Memory Space     2 GB
0xFFFF800080000000         Kernel Code         Variable
0xFFFF800100000000         Kernel Data         Variable
0xFFFF800200000000         Kernel Heap         Variable
0xFFFF800400000000         Per-CPU Structures   4 MB per CPU
0xFFFFFFFFFFFFFFFF         Kernel Space End     128 TB
```

### Paging Scheme

#### Page Sizes
- **4KB Pages**: Standard page size for fine-grained control
- **2MB Pages**: Large pages for kernel code/data
- **1GB Pages**: Huge pages for large contiguous mappings

#### Page Table Hierarchy (4-Level Paging)

```
Linear Address (48-bit)
│
├─ Level 4 (PML4)  [47:39] 9 bits → 512 entries
│ └─ Level 3 (PDPT)[38:30] 9 bits → 512 entries
│   └─ Level 2 (PD) [29:21] 9 bits → 512 entries
│     └─ Level 1 (PT)[20:12] 9 bits → 512 entries
└─ Offset [11:0] 12 bits → 4KB offset within page
```

#### Page Table Entry (PTE) Structure

```
Bits [63:52]    Reserved
Bit  [51:12]    Physical Address (40 bits)
Bit  [11:9]     Available (for OS use)
Bit  [8]        Global (TLB persistence)
Bit  [7]        PAT (Page Attribute Table)
Bit  [6]        Dirty (page written to)
Bit  [5]        Accessed (page accessed)
Bit  [4]        PCD (cache disable)
Bit  [3]        PWT (write-through)
Bit  [2]        User/Supervisor (U/S)
Bit  [1]        Writable (R/W)
Bit  [0]        Present (P)
```

### Memory Allocation

#### Physical Memory Manager (PMM)

```
Physical RAM Layout
┌──────────────────────────────────────┐
│ Bootloader/BIOS (0x0 - 0x1000)       │ Unmapped
├──────────────────────────────────────┤
│ Kernel Code (0x100000 - 0x200000)    │
├──────────────────────────────────────┤
│ Kernel Data (0x200000 - 0x300000)    │
├──────────────────────────────────────┤
│ Free Pages                           │ <- Buddy allocator tracks
│                                      │
│                                      │
└──────────────────────────────────────┘
```

#### Buddy Allocator

- **Orders**: 0 to 19 (supporting 2^0 to 2^19 pages = 4KB to 2GB)
- **Free Lists**: One per order
- **Coalescing**: Buddies merge when both freed
- **Fragmentation**: Minimized through buddy system

```c
struct buddy_pool {
    uint64_t free_list[20];    // Free lists for orders 0-19
    uint32_t total_pages;
    uint32_t free_pages;
};
```

#### Kernel Heap Allocator

- **Type**: Boundary-tagged allocator
- **Structure**: Free blocks maintain size in boundary tags
- **Allocation**: First-fit search for available block
- **Coalescing**: Adjacent free blocks merge automatically
- **Features**: Works with buddy allocator for slab allocation

---

## CPU Architecture

### CPU State Management

#### Control Registers

| Register | Purpose | Relevant Bits |
|----------|---------|---------------|
| **CR0** | Control register 0 | PE (Protected Mode), PG (Paging) |
| **CR2** | Page fault linear address | Fault address on #PF |
| **CR3** | Page table base | PML4 table physical address |
| **CR4** | Control register 4 | PAE, PSE, SMEP, SMAP |

#### Segment Registers (64-bit)

In long mode, segment bases are generally 0, but selectors still control privilege:

```
GDT Entry 0:  NULL (required)
GDT Entry 1:  KERNEL_CODE (Ring 0)
GDT Entry 2:  KERNEL_DATA (Ring 0)
GDT Entry 3:  USER_CODE (Ring 3)
GDT Entry 4:  USER_DATA (Ring 3)
```

#### EFLAGS Register

```
Bit 0:  Carry Flag (CF)
Bit 2:  Parity Flag (PF)
Bit 4:  Auxiliary Carry (AF)
Bit 6:  Zero Flag (ZF)
Bit 7:  Sign Flag (SF)
Bit 8:  Trap Flag (TF)
Bit 9:  Interrupt Flag (IF)
Bit 10: Direction Flag (DF)
Bit 11: Overflow Flag (OF)
Bit 12-13: I/O Privilege Level (IOPL)
Bit 14: Nested Task (NT)
Bit 16: Resume Flag (RF)
Bit 17: Virtual 8086 Mode (VM)
Bit 18: Alignment Check (AC)
Bit 19: Virtual Interrupt Flag (VIF)
Bit 20: Virtual Interrupt Pending (VIP)
Bit 21: ID Flag (ID)
```

### CPU Exception Types

```
Exception # | Name                    | Error Code | Handler
────────────┼────────────────────────┼────────────┼─────────
0           | Divide Error           | No         | isr_0
1           | Debug Exception        | No         | isr_1
2           | NMI Interrupt          | No         | isr_2
3           | Breakpoint             | No         | isr_3
4           | Overflow               | No         | isr_4
5           | Bound Range Exceeded   | No         | isr_5
6           | Invalid Opcode         | No         | isr_6
7           | Device Not Available   | No         | isr_7
8           | Double Fault           | Yes        | isr_8
9           | Coprocessor Overrun    | No         | isr_9
10          | Invalid TSS            | Yes        | isr_10
11          | Segment Not Present    | Yes        | isr_11
12          | Stack Segment Fault    | Yes        | isr_12
13          | General Protection     | Yes        | isr_13
14          | Page Fault             | Yes        | isr_14
15          | (Reserved)             | No         | isr_15
16          | Floating Point Error   | No         | isr_16
17          | Alignment Check        | Yes        | isr_17
18          | Machine Check          | No         | isr_18
19          | SIMD FP Exception      | No         | isr_19
```

---

## Boot Process

### Detailed Boot Sequence

```
1. POWER ON / RESET
   ↓
2. CPU in Real Mode (16-bit)
   - Processor starts at 0xFFFFFFF0 (reset vector)
   - BIOS/UEFI firmware runs
   - Firmware loads bootloader to 0x7C00
   ↓
3. Bootloader Starts (16-bit)
   
   3a. Check for real mode
   3b. Disable interrupts (CLI)
   3c. Save boot drive number
   3d. Setup stack (0x7C00)
   ↓
4. Enable A20 Gate
   - Enable memory access beyond 1MB
   - Use keyboard controller method
   ↓
5. Load 32-bit GDT
   - Null descriptor (required)
   - Kernel code segment (0x08)
   - Kernel data segment (0x10)
   ↓
6. Switch to Protected Mode
   - Load GDT register (LGDT)
   - Set CR0.PE bit
   - Far jump to 32-bit code
   ↓
7. 32-bit Protected Mode
   - Load data segment registers
   - Setup 32-bit stack
   - Create identity-mapped page tables
   ↓
8. Setup 4-Level Paging
   - PML4 table at 0x1000
   - PDPT at 0x2000
   - PD at 0x3000
   - 1:1 identity mapping first 4GB
   ↓
9. Enable Long Mode
   - Load 64-bit GDT
   - Set EFER.LME (MSR 0xC0000080)
   - Set CR0.PG (enable paging)
   ↓
10. Switch to 64-bit Long Mode
    - Far jump to 64-bit code
    - CPU now in 64-bit mode
    ↓
11. Kernel Initialization (kernel_main)
    
    11a. Initialize Serial Port
         - Setup COM1 (0x3F8)
         - 115200 baud
         - 8N1 format
    
    11b. Setup Global Descriptor Table (GDT)
         - Load 64-bit GDT
         - Configure privilege levels
    
    11c. Setup Interrupt Descriptor Table (IDT)
         - 256 IDT entries
         - Exception handlers
         - Interrupt handlers
    
    11d. Initialize Memory Manager
         - Setup physical page tracker
         - Initialize buddy allocator
         - Setup kernel heap
    
    11e. Initialize Process/Thread Manager
         - Create first process (idle)
         - Setup scheduler queues
         - Initialize context structures
    
    11f. Enable Interrupts
         - Set IF flag
         - System ready for preemption
    ↓
12. Kernel Main Loop
    - Handle interrupts
    - Schedule processes
    - Manage system resources
    - Wait for interrupt (HLT)
```

---

## Kernel Subsystems

### 1. Memory Management Subsystem

#### Components

```
Memory Manager
├── Physical Memory Manager (PMM)
│   ├── Page Frame Database
│   ├── Buddy Allocator
│   ├── Page Allocation
│   └── Page Deallocation
│
├── Virtual Memory Manager (VMM)
│   ├── Page Table Manager
│   ├── TLB Management
│   ├── Virtual Address Space
│   └── Demand Paging (future)
│
└── Heap Allocator
    ├── malloc/free
    ├── Boundary Tags
    ├── Coalescing
    └── Fragmentation Tracking
```

#### Key Operations

```
// Physical allocation
page_t *alloc_page(void);          // Allocate 1 page
page_t *alloc_pages(int order);    // Allocate 2^order pages

// Virtual mapping
void map_page(uint64_t vaddr, uint64_t paddr, uint32_t flags);
void unmap_page(uint64_t vaddr);

// Heap allocation
void *malloc(size_t size);
void free(void *ptr);
```

### 2. Process Management Subsystem

#### Process Structure

```c
struct process {
    uint32_t pid;                    // Process ID
    enum process_state state;        // Current state
    
    // Memory
    uint64_t *page_table;            // PML4 base
    uint64_t heap_start, heap_end;   // Heap bounds
    uint64_t stack_start;            // Stack base
    
    // Execution context
    struct cpu_context context;      // Saved registers
    
    // Scheduling
    uint32_t priority;               // 0-31 (0=highest)
    uint32_t quantum;                // Time slice
    uint64_t total_time;             // Total CPU time
    
    // Resources
    int fd_table[256];               // File descriptors
    
    // Linked list
    struct process *next, *prev;
};
```

#### Process States

```
┌─────────────┐
│  CREATED    │
└──────┬──────┘
       ↓
┌─────────────┐      ┌──────────────┐
│   READY     │←────→│   RUNNING    │
└──────┬──────┘      └──────┬───────┘
       │                    │
       │ Block on resource  │ Preempted
       ↓                    │
┌─────────────┐             │
│   BLOCKED   │─────────────┘
└──────┬──────┘
       │ Resource available
       ↓
    (back to READY)
       │
       │ exit()
       ↓
┌─────────────┐
│ TERMINATED  │
└─────────────┘
```

#### Scheduler Algorithm

- **Type**: Preemptive Round-Robin with Priority
- **Queues**: One per priority level
- **Quantum**: 20ms (configurable)
- **Aging**: Lower priority after quantum expires

```
// Scheduling decision
next_process = select_from_ready_queue();
if (time_quantum_expired) {
    current_process.priority--;
    move_to_queue(current_process);
}
context_switch_to(next_process);
```

### 3. Interrupt and Exception Handling

#### Interrupt Routing

```
Hardware Interrupt/Exception
   ↓
CPU Interrupt Logic
   ↓
IDT Lookup (64 entries × 13 = 832 possible)
   ↓
ISR/IRQ Handler Execution
   ↓
Handler determines action:
   - Continue current process
   - Wake blocked process
   - Schedule different process
   - System call dispatch
   - Exception recovery
```

#### System Call Interface

```
System Call (SYSCALL or INT 0x80)
   │
   ├─ Arguments in registers
   │  RDI, RSI, RDX, R10, R8, R9
   │
   └─ Syscall number in RAX
      
      Dispatcher looks up syscall table
      ↓
      Call appropriate handler
      ↓
      Return value in RAX
```

### 4. Device Driver Subsystem

#### Driver Architecture

```
Device Driver Framework
│
├── Serial Driver (COM1)
│   ├── Initialization
│   ├── Output (putchar)
│   ├── Input (getchar)
│   └── Interrupt Handler
│
├── Keyboard Driver
│   ├── PS/2 Controller Init
│   ├── Scancode Translation
│   ├── Keymap
│   └── Buffer Management
│
├── Disk Driver
│   ├── ATA/SATA Support
│   ├── CHS/LBA Translation
│   ├── DMA Setup
│   └── I/O Request Queuing
│
└── Graphics Driver
    ├── VGA Mode Setup
    ├── Framebuffer Access
    ├── Text Mode Console
    └── Cursor Management
```

### 5. File System Subsystem

#### File System Structure

```
Filesystem Layout
┌──────────────────────────────────────┐
│ Boot Sector (512B)                   │  0x0
├──────────────────────────────────────┤
│ Superblock (4KB)                     │  0x1000
│ - Magic number                       │
│ - Block size                         │
│ - Total blocks                       │
│ - Free blocks                        │
│ - Inode count                        │
├──────────────────────────────────────┤
│ Inode Table (4KB per block)           │  0x2000...
│ - Up to 1000 inodes (prototype)      │
│ - 128 bytes per inode                │
├──────────────────────────────────────┤
│ Block Bitmap (4KB)                   │  ...
│ - Track allocated/free blocks        │
├──────────────────────────────────────┤
│ Data Blocks (4KB each)               │  ...
│ - Actual file data                   │
│ - Directory entries                  │
└──────────────────────────────────────┘
```

#### Inode Structure

```c
struct inode {
    uint32_t ino;              // Inode number
    enum file_type type;       // File/Dir/Link/Block/Char
    uint32_t uid, gid;         // Owner
    uint32_t permissions;      // 0o755 style
    uint64_t size;             // File size
    uint64_t created;          // Creation timestamp
    uint64_t modified;         // Modification timestamp
    uint32_t link_count;       // Hard link count
    uint32_t block_count;      // Number of blocks
    uint32_t blocks[12];       // Direct block pointers
    uint32_t indirect;         // Single indirect
    uint32_t double_indirect;  // Double indirect
    uint32_t triple_indirect;  // Triple indirect
};
```

### 6. Security Module

#### User/Group System

```c
struct user {
    uint32_t uid;              // User ID
    char username[32];
    uint32_t gid;              // Primary group
    char home[256];
    char shell[256];
};

struct group {
    uint32_t gid;              // Group ID
    char name[32];
    uint32_t *members;         // UIDs in group
};
```

#### Permission Model

```
File Permissions (9 bits):
┌─────────┬─────────┬─────────┐
│ Owner   │ Group   │ Others  │
├─────────┼─────────┼─────────┤
│ R W X   │ R W X   │ R W X   │
└─────────┴─────────┴─────────┘

R (Read):    4
W (Write):   2
X (Execute): 1

Example: 0o755 = 111 101 101 = rwxr-xr-x
```

#### Capability System

```
Process Capabilities:
- CAP_SYS_ADMIN      // Administrative operations
- CAP_NET_ADMIN      // Network management
- CAP_SYS_RESOURCE   // Resource limits
- CAP_SETUID         // Change UID
- CAP_SETGID         // Change GID
- CAP_DAC_OVERRIDE   // Override permissions
- CAP_DAC_READ_SEARCH // Read/search override
- CAP_SYS_PTRACE     // Ptrace capability
... and more
```

---

## Process Management

### Context Switching

#### Detailed Context Switch Flow

```
1. Timer Interrupt
   └─ Timer ISR executed
      └─ Schedule next process
         └─ switch_context(current, next)

2. Save Current Context
   └─ All registers pushed to kernel stack
      - Segment registers
      - General purpose registers
      - Control registers (CR2, CR3)

3. Update Page Tables
   └─ Load new process's CR3 (PML4 base)
      - Flushes TLB
      - New virtual address space active

4. Load New Context
   └─ Restore all registers from new process
      - Segment registers
      - Stack pointer
      - Instruction pointer

5. Return from Interrupt (IRETQ)
   └─ Restore RFLAGS
      └─ Restore CS:RIP
         └─ New process execution continues
```

#### Context Switch Code Flow

```c
void context_switch(struct process *from, struct process *to) {
    // Save current CPU state
    cpu_context_t ctx;
    asm("mov %%rax, %0" : "=m"(ctx.rax));
    // ... save all registers
    from->context = ctx;
    
    // Update memory context
    asm("mov %0, %%cr3" : : "r"(to->page_table));
    
    // Load new CPU state
    asm("mov %0, %%rax" : : "m"(to->context.rax));
    // ... restore all registers
    
    // Jump to new instruction pointer
    asm("jmp *%0" : : "m"(to->context.rip));
}
```

---

## Interrupt and Exception Handling

### Exception Handler Template

```c
void exception_handler(struct interrupt_context *ctx) {
    uint64_t int_num = ctx->int_num;
    uint64_t error_code = ctx->error_code;
    uint64_t fault_addr = (int_num == 14) ? read_cr2() : 0;
    
    switch(int_num) {
        case 0:  // Divide by zero
            handle_divide_error(ctx);
            break;
        case 14: // Page fault
            handle_page_fault(ctx, fault_addr);
            break;
        case 13: // General protection
            handle_gpf(ctx, error_code);
            break;
        // ... other exceptions
        default:
            kernel_panic("Unhandled exception");
    }
}
```

### Page Fault Handling

```c
void handle_page_fault(struct interrupt_context *ctx, uint64_t fault_addr) {
    uint32_t error_code = ctx->error_code;
    
    // Decode error code
    bool present = (error_code & 1);      // Page present?
    bool write = (error_code & 2);        // Write or read?
    bool user = (error_code & 4);         // User or kernel?
    bool reserved = (error_code & 8);     // Reserved bit?
    bool instruction = (error_code & 16); // Instruction fetch?
    
    if (!present) {
        // Page not mapped - try to allocate
        if (is_stack_region(fault_addr)) {
            expand_stack(fault_addr);
            return;
        }
        if (is_heap_region(fault_addr)) {
            expand_heap(fault_addr);
            return;
        }
    }
    
    if (reserved) {
        // Reserved bit set - always fault
        kernel_panic("Reserved bit in page table");
    }
    
    // Unrecoverable fault
    kernel_panic("Unrecoverable page fault");
}
```

---

## Security Architecture

### Stack Canary Protection

```c
// Stack canary placement
Function Stack:
┌───────────────────────┐
│ Return Address        │ ← Can be overwritten
├───────────────────────┤
│ Stack Canary          │ ← Checked before return
├───────────────────────┤
│ Local Variables       │
│                       │
└───────────────────────┘

// Function prologue
push rbp
mov rbp, rsp
mov rax, [__stack_chk_guard]  // Load canary
mov [rbp - 8], rax            // Store on stack

// Function epilogue
mov rax, [rbp - 8]            // Load canary
cmp rax, [__stack_chk_guard]  // Compare with guard
jne __stack_chk_fail          // Halt if mismatch
pop rbp
ret
```

### Memory Protection Features

```
1. NX Bit (No-Execute)
   - Data pages marked non-executable
   - Code pages marked read-only
   - Return-oriented programming prevention

2. Address Space Layout Randomization (ASLR)
   - Kernel base randomized (future)
   - Stack base randomized (future)
   - Heap base randomized (future)
   - Mmap addresses randomized (future)

3. Read-Only Code Sections
   - Text segment: read-only + execute
   - Rodata segment: read-only
   - Data segment: read-write (no execute)

4. Write-Protected Page Tables
   - Page table entries write-protected (future)
   - Shadow page tables (future)
```

### Permission Enforcement

```c
// Check file access
bool check_file_permission(struct inode *inode, uint32_t uid, int perms) {
    if (uid == 0) return true;  // Root can do anything
    
    if (inode->uid == uid) {
        // Check owner permissions
        return (inode->permissions >> 6) & perms;
    } else if (inode->gid == user_gid(uid)) {
        // Check group permissions
        return (inode->permissions >> 3) & perms;
    } else {
        // Check other permissions
        return inode->permissions & perms;
    }
}
```

---

## I/O Architecture

### I/O Port Access

```c
// Port I/O instructions
inb(port)  → al      // Read byte
inw(port)  → ax      // Read word
inl(port)  → eax     // Read dword
outb(port, al)       // Write byte
outw(port, ax)       // Write word
outl(port, eax)      // Write dword

// Example: Serial port output
#define SERIAL_PORT 0x3F8
outb(SERIAL_PORT, 'A');  // Send character 'A'
```

### Memory-Mapped I/O

```c
// I/O through memory mapping
volatile uint8_t *io_addr = (volatile uint8_t *)0xFFFF800040000000;
*io_addr = 0x42;     // Write to I/O device
uint8_t val = *io_addr;  // Read from I/O device
```

### DMA (Direct Memory Access)

```c
// DMA descriptor setup (simplified)
struct dma_desc {
    uint64_t source;    // Source address
    uint64_t dest;      // Destination address
    uint32_t size;      // Transfer size
    uint32_t control;   // Control flags
};

// Program DMA
dma_desc.source = disk_buffer_phys;
dma_desc.dest = memory_buffer_phys;
dma_desc.size = 4096;
outl(DMA_CONTROL_PORT, start_transfer);
```

---

## Design Decisions

### 1. Why 64-bit Architecture?

- **Larger Address Space**: 48-bit effective (128 TB user, 128 TB kernel)
- **Better Registers**: 16 general-purpose registers (vs 8 in 32-bit)
- **Modern Standard**: Most systems now 64-bit
- **Security**: Better ASLR support with larger address space

### 2. Why 4KB Page Size?

- **Standard**: De facto standard for most OSes
- **Granularity**: Fine-grained control over memory
- **TLB Efficiency**: Good cache line alignment
- **Flexibility**: Can use larger pages when needed (2MB, 1GB)

### 3. Why Buddy Allocator?

- **Efficient**: O(log n) allocation and deallocation
- **Coalescing**: Automatic merging of adjacent blocks
- **Fragmentation**: Minimizes external fragmentation
- **Simple**: Straightforward to implement

### 4. Why Round-Robin Scheduling?

- **Fairness**: All processes get equal time
- **Simplicity**: Easy to implement correctly
- **Predictability**: Bounded latency for task switching
- **Scalability**: Works well with priority levels

### 5. Why Interrupt-Driven?

- **Efficiency**: CPU doesn't waste cycles polling
- **Responsiveness**: Immediate reaction to events
- **Power**: CPU can sleep (HLT) when idle
- **Priority**: Important events handled immediately

---

## Performance Considerations

### Optimization Techniques

```
1. Inline Functions
   - Avoid function call overhead
   - Critical path optimization

2. TLB Optimization
   - Keep hot translations in TLB
   - Use large pages for kernel code

3. Cache Locality
   - Related data near each other
   - Minimize cache misses

4. Lazy Evaluation
   - Defer work until needed
   - Copy-on-write semantics

5. Fast Paths
   - Optimize common cases
   - Slow paths for exceptions
```

### Profiling Points

```
Kernel Profiling:
- Context switch overhead
- Interrupt handler latency
- Page fault handling time
- System call latency
- Memory allocation time
- Scheduler decision time
```

---

## Future Architecture Enhancements

### Planned Features

1. **NUMA Support**: Multi-socket memory hierarchy
2. **Virtualization**: EPT/NPT for guest OSes
3. **Microkernel Architecture**: Modular kernel design
4. **Lock-Free Data Structures**: Reduced contention
5. **SMEP/SMAP**: Kernel data access protection
6. **Secure Enclave**: TEE support

---

**Document Version**: 1.0
**Last Updated**: 2026-04-21
**Status**: Comprehensive Architecture Reference
