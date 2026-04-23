// SecureOS-64 Enhanced Memory Management
// Support for 1GB+ RAM with buddy allocator and virtual memory

#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

#include "types.h"

// ============================================================================
// Memory Architecture Constants
// ============================================================================

// Assume 1GB minimum, support up to 256GB
#define MIN_RAM_SIZE (1024 * 1024 * 1024)           // 1GB
#define MAX_RAM_SIZE (256 * 1024 * 1024 * 1024)     // 256GB

// Page sizes
#define PAGE_SIZE_4K    (4 * 1024)          // 4KB small pages
#define PAGE_SIZE_2M    (2 * 1024 * 1024)   // 2MB large pages
#define PAGE_SIZE_1G    (1024 * 1024 * 1024) // 1GB huge pages

#define PAGE_SHIFT_4K   12
#define PAGE_SHIFT_2M   21
#define PAGE_SHIFT_1G   30

// ============================================================================
// Buddy Allocator Configuration
// ============================================================================

#define BUDDY_MIN_ORDER 12      // Minimum block: 4KB (2^12)
#define BUDDY_MAX_ORDER 30      // Maximum block: 1GB (2^30)
#define BUDDY_NUM_ORDERS (BUDDY_MAX_ORDER - BUDDY_MIN_ORDER + 1)

// Memory block states
#define BLOCK_FREE      0
#define BLOCK_ALLOCATED 1
#define BLOCK_BUDDY     2

struct buddy_block {
    uint32_t order;             // Block order (power of 2)
    uint8_t state;              // Block state
    uint8_t flags;              // Block flags
    struct buddy_block *next;   // Next free block in list
    struct buddy_block *prev;   // Previous free block in list
};

struct buddy_allocator {
    struct buddy_block *free_lists[BUDDY_NUM_ORDERS];  // Free lists by order
    uint64_t total_memory;      // Total memory managed
    uint64_t free_memory;       // Free memory available
    uint32_t allocations;       // Number of allocations
    uint32_t fragmentations;    // Fragmentation counter
};

// ============================================================================
// Page Table Structures (x86-64)
// ============================================================================

// Page table entry flags
#define PT_PRESENT      0x0001  // Present in memory
#define PT_WRITE        0x0002  // Writable
#define PT_USER         0x0004  // User mode accessible
#define PT_WT           0x0008  // Write-through
#define PT_CD           0x0010  // Cache disable
#define PT_ACCESSED     0x0020  // Accessed
#define PT_DIRTY        0x0040  // Dirty (modified)
#define PT_PAT          0x0080  // Page attribute table
#define PT_GLOBAL       0x0100  // Global translation
#define PT_AVAIL        0x0E00  // Available for OS (bits 9-11)
#define PT_NX           0x8000000000000000ULL  // No execute

// Large page flags
#define PT_PS           0x0080  // Page size (large pages)
#define PT_PAT_LARGE    0x1000  // PAT for large pages

typedef uint64_t pte_t;         // Page table entry

// ============================================================================
// Virtual Memory Management
// ============================================================================

#define VM_MAX_ZONES 8          // Maximum memory zones

enum vm_zone_type {
    VM_ZONE_DMA = 0,            // DMA-able memory (< 16MB)
    VM_ZONE_NORMAL = 1,         // Normal memory (16MB - 1GB)
    VM_ZONE_HIGHMEM = 2         // High memory (> 1GB)
};

struct vm_zone {
    enum vm_zone_type type;
    uint64_t start_pfn;         // Start page frame number
    uint64_t end_pfn;           // End page frame number
    uint64_t free_pages;        // Free pages in zone
    struct buddy_allocator *allocator;
};

struct vm_manager {
    struct vm_zone zones[VM_MAX_ZONES];
    uint32_t num_zones;
    uint64_t total_pages;
    uint64_t free_pages;
    
    // Page table root
    pte_t *kernel_pgd;          // Kernel page global directory
    
    // Statistics
    uint64_t page_faults;
    uint64_t swaps;
    uint32_t page_reclaims;
};

// ============================================================================
// Physical Memory Management
// ============================================================================

#define MAX_PHYSICAL_REGIONS 32

struct physical_region {
    uint64_t start_addr;        // Start physical address
    uint64_t end_addr;          // End physical address
    uint32_t type;              // Region type (RAM, MMIO, reserved)
    uint32_t flags;             // Region flags
};

struct pmm_manager {
    struct physical_region regions[MAX_PHYSICAL_REGIONS];
    uint32_t num_regions;
    uint64_t total_ram;
    uint64_t available_ram;
};

// ============================================================================
// Memory Allocator Interface
// ============================================================================

// Initialization
int memory_manager_init(uint64_t ram_size);
int buddy_allocator_init(struct buddy_allocator *alloc, uint64_t size);
int virtual_memory_init(void);
int physical_memory_detect(void);

// Physical memory operations
uint64_t pmm_allocate(uint32_t order);       // Allocate by order (2^order bytes)
uint64_t pmm_allocate_pages(uint32_t count); // Allocate by page count
int pmm_free(uint64_t addr, uint32_t order);
int pmm_free_pages(uint64_t addr, uint32_t count);

// Virtual memory operations
uint64_t vmm_allocate(uint32_t order);       // Allocate virtual memory
uint64_t vmm_allocate_pages(uint32_t count);
int vmm_free(uint64_t vaddr, uint32_t order);
int vmm_map_page(uint64_t vaddr, uint64_t paddr, uint32_t flags);
int vmm_unmap_page(uint64_t vaddr);

// Memory zone operations
struct vm_zone *vmm_find_zone(enum vm_zone_type type);
uint64_t vmm_alloc_from_zone(enum vm_zone_type type, uint32_t count);

// Buddy allocator operations
uint64_t buddy_alloc(struct buddy_allocator *alloc, uint32_t order);
int buddy_free(struct buddy_allocator *alloc, uint64_t addr, uint32_t order);
void buddy_coalesce(struct buddy_allocator *alloc, uint64_t addr, uint32_t order);
int buddy_is_available(struct buddy_allocator *alloc, uint32_t order);

// Page table operations
pte_t *vmm_create_page_table(void);
int vmm_page_table_map(pte_t *pgd, uint64_t vaddr, uint64_t paddr, uint32_t flags);
int vmm_page_table_unmap(pte_t *pgd, uint64_t vaddr);
int vmm_flush_tlb(void);
int vmm_flush_tlb_single(uint64_t vaddr);

// Memory statistics
uint64_t memory_get_total(void);
uint64_t memory_get_free(void);
uint64_t memory_get_used(void);
uint32_t memory_get_fragmentation(void);

// Memory protection
int memory_protect_region(uint64_t addr, uint64_t size, uint32_t flags);
int memory_unprotect_region(uint64_t addr, uint64_t size);

// Large pages
int memory_enable_large_pages(void);
int memory_allocate_large_page(uint64_t *vaddr, uint64_t *paddr);

// Swap (future)
int memory_enable_swapping(const char *swap_file);
int memory_page_out(uint64_t vaddr);
int memory_page_in(uint64_t vaddr);

// Debug/statistics
void memory_dump_stats(void);
void memory_dump_zones(void);
void buddy_dump_freelist(struct buddy_allocator *alloc);

#endif // MEMORY_MANAGER_H
