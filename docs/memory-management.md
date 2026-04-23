# SecureOS-64 Memory Management Documentation

## Overview

SecureOS-64 implements a robust memory management system designed to efficiently handle machines with 1GB of RAM or more. The memory manager combines physical memory management with virtual memory translation, utilizing a buddy allocator for efficient allocation patterns and supporting multiple page sizes for flexibility.

## Architecture

### Memory Management Layers

```
Application Layer
      ↓
Virtual Memory Layer (VMM) - Address translation
      ↓
Physical Memory Manager (PMM) - Buddy allocator
      ↓
Hardware (Memory Controller, MMU, Page Tables)
```

### Key Features

- **Buddy Allocator:** Efficient allocation with minimal fragmentation
- **Multiple Page Sizes:** 4KB, 2MB, and 1GB pages
- **Virtual Memory:** Full 64-bit virtual address space
- **Memory Zones:** DMA, Normal, and HighMem zones
- **Page Protection:** Configurable read/write/execute bits
- **Memory Statistics:** Tracking fragmentation and usage

## Physical Memory Layout

### Memory Organization

```
0x00000000 - 0x000003FF    Real Mode IVT (1KB)
0x00000400 - 0x000004FF    BIOS Data Area
0x00000500 - 0x00007BFF    Boot Loader Area
0x00007C00 - 0x00007DFF    Boot Sector (512 bytes)
0x00007E00 - 0x0009FFFF    Boot Loader (632KB)

0x00100000 - 0x00FFFFFF    Kernel Code/Data (15MB)
0x01000000 - 0x3FFFFFFF    User Space (1GB - 16MB)

0x40000000 - 0xFFFFFFFF    Extended Memory (3GB - 1GB)
```

## Buddy Allocator

### How It Works

The buddy allocator manages free memory blocks by maintaining lists of free blocks at different sizes:

```
Order 0: 1KB blocks
Order 1: 2KB blocks
Order 2: 4KB blocks
...
Order 20: 1GB blocks
```

When allocation fails at a given order, a higher-order block is split.
When adjacent blocks are freed, they're coalesced back together.

### Allocation Algorithm

```c
uint64_t buddy_alloc(uint32_t order) {
    // Try to find free block at this order
    if (free_lists[order] != NULL) {
        block = free_lists[order];
        remove_from_list(block);
        mark_as_allocated(block);
        return block_address;
    }
    
    // Try splitting a larger block
    if (order < MAX_ORDER) {
        larger_block = buddy_alloc(order + 1);
        if (larger_block) {
            buddy = larger_block + (1 << order);
            add_to_freelist(buddy, order);
            return larger_block;
        }
    }
    
    return 0;  // Allocation failed
}
```

### Deallocation and Coalescing

```c
int buddy_free(uint64_t addr, uint32_t order) {
    block = get_block(addr);
    block->state = FREE;
    
    // Try to coalesce with buddy
    buddy_addr = addr ^ (1 << order);
    buddy = get_block(buddy_addr);
    
    if (buddy->free && buddy->order == order) {
        // Merge blocks
        merged = min(addr, buddy_addr);
        merged->order = order + 1;
        
        // Recursively coalesce
        buddy_free(merged, order + 1);
    } else {
        // Add to freelist
        add_to_freelist(block, order);
    }
    
    return 0;
}
```

## Virtual Memory Management

### Memory Zones

The virtual address space is divided into zones for different purposes:

#### DMA Zone (0 - 16MB)
- Used for DMA operations that require low physical addresses
- Limited but fast for ISA/PCI devices
- Allocated sparingly for DMA buffers

#### Normal Zone (16MB - 1GB)
- Primary allocation zone for kernel and user space
- Good balance of physical address space
- Default for most allocations

#### HighMem Zone (> 1GB)
- Used on systems with > 1GB RAM
- Not directly addressable on 32-bit systems
- Managed through kernel virtual space

### Page Table Structure

SecureOS-64 uses standard x86-64 4-level page tables:

```
Virtual Address (64-bit):
┌─────┬─────┬─────┬─────┬──────────────┐
│ PML4│ PDP │ PD  │ PT  │  Offset      │
│ 9b  │ 9b  │ 9b  │ 9b  │  12b (4KB)   │
└─────┴─────┴─────┴─────┴──────────────┘

PML4 (Page Map Level 4) - Top level
  ↓ (indexes 512 entries)
PDP (Page Directory Pointer) - 1GB pages
  ↓ (indexes 512 entries)
PD (Page Directory) - 2MB pages
  ↓ (indexes 512 entries)
PT (Page Table) - 4KB pages
  ↓ (indexes 512 entries)
Physical Address
```

### Page Table Entry (PTE)

```c
struct page_table_entry_t {
    uint64_t present : 1;          // Page is in physical memory
    uint64_t read_write : 1;       // Page is writable (0 = read-only)
    uint64_t user : 1;            // User-mode access allowed
    uint64_t write_through : 1;   // Write-through caching
    uint64_t cache_disabled : 1;  // Caching disabled
    uint64_t accessed : 1;        // Page was accessed
    uint64_t dirty : 1;           // Page was written to
    uint64_t page_size : 1;       // Page size (0 = 4KB, 1 = 2MB/1GB)
    uint64_t global : 1;          // Global page (not flushed on CR3 write)
    uint64_t reserved : 3;
    uint64_t physical_address : 40; // Physical page number
    uint64_t reserved2 : 11;
    uint64_t execute_disable : 1;  // No-execute bit
};
```

## API Reference

### Physical Memory Allocation

#### `uint64_t pmm_allocate(uint32_t order)`

Allocate physical memory using buddy allocator.

**Parameters:**
- `order`: Block order (0-20, where size = 1KB * 2^order)

**Returns:**
- Physical address on success
- `0` on failure

**Example:**
```c
// Allocate 4KB (order 2)
uint64_t phys_addr = pmm_allocate(2);
if (phys_addr == 0) {
    serial_write("Allocation failed\n");
}
```

#### `uint64_t pmm_allocate_pages(uint32_t count)`

Allocate specific number of pages (4KB each).

**Parameters:**
- `count`: Number of 4KB pages

**Returns:**
- Physical address of first page
- `0` on failure

**Example:**
```c
// Allocate 16KB (4 pages)
uint64_t addr = pmm_allocate_pages(4);
```

#### `int pmm_free(uint64_t addr, uint32_t order)`

Free allocated physical memory.

**Parameters:**
- `addr`: Physical address to free
- `order`: Original allocation order

**Returns:**
- `0` on success
- Negative error code on failure

**Example:**
```c
uint64_t addr = pmm_allocate(10);  // Allocate 1MB
// ... use memory ...
pmm_free(addr, 10);  // Free 1MB
```

#### `int pmm_free_pages(uint64_t addr, uint32_t count)`

Free specific number of pages.

**Parameters:**
- `addr`: Physical address of first page
- `count`: Number of pages to free

**Returns:**
- `0` on success
- Negative error code on failure

### Virtual Memory Allocation

#### `uint64_t vmm_allocate(uint32_t order)`

Allocate virtual memory.

**Parameters:**
- `order`: Block order

**Returns:**
- Virtual address on success
- `0` on failure

**Example:**
```c
// Allocate 4KB in virtual space
uint64_t virt_addr = vmm_allocate(2);
```

#### `uint64_t vmm_allocate_pages(uint32_t count)`

Allocate specific number of virtual pages.

**Parameters:**
- `count`: Number of pages

**Returns:**
- Virtual address of first page
- `0` on failure

### Memory Statistics

#### `uint64_t memory_get_total(void)`

Get total available memory.

**Returns:**
- Total memory in bytes

#### `uint64_t memory_get_free(void)`

Get currently free memory.

**Returns:**
- Free memory in bytes

#### `uint64_t memory_get_used(void)`

Get currently used memory.

**Returns:**
- Used memory in bytes

#### `uint32_t memory_get_fragmentation(void)`

Get memory fragmentation percentage.

**Returns:**
- Fragmentation as percentage (0-100)

### Utility Functions

#### `void memory_dump_stats(void)`

Print memory statistics to serial console.

**Output:**
```
[MEMORY] Memory Statistics:
  Total: 1024 MB
  Used: 256 MB
  Free: 768 MB
  Fragmentation: 5%
```

#### `void memory_dump_zones(void)`

Print memory zone information.

**Output:**
```
[MEMORY] Memory Zones:
  Zone 0 (DMA): 4096 free pages
  Zone 1 (NORMAL): 262144 free pages
  Zone 2 (HIGHMEM): 1048576 free pages
```

#### `void buddy_dump_freelist(struct buddy_allocator *alloc)`

Print buddy allocator free list.

**Output:**
```
[MEMORY] Buddy Freelist:
  Order 10 (1 MB): 8 blocks
  Order 12 (4 MB): 4 blocks
  Order 15 (32 MB): 2 blocks
```

## Memory Initialization

### Startup Sequence

```c
// In kernel_main()
memory_manager_init(ram_size);
```

This performs:

1. **Physical Memory Detection**
   - Scans E820 memory map
   - Identifies usable RAM regions
   - Initializes PMM with available memory

2. **Virtual Memory Setup**
   - Creates memory zones
   - Initializes page tables
   - Maps kernel space

3. **Buddy Allocator Initialization**
   - Creates free lists
   - Adds initial free blocks
   - Sets up fragmentation tracking

4. **Verification**
   - Tests allocation/deallocation
   - Verifies page table setup
   - Confirms memory statistics

## Best Practices

### 1. Check Allocation Results

Always verify successful allocation:

```c
uint64_t addr = pmm_allocate(10);
if (addr == 0) {
    serial_write("ERROR: Memory allocation failed\n");
    return -1;
}
```

### 2. Proper Alignment

Understand alignment requirements:

```c
// 4KB aligned (page size)
uint64_t page_aligned = pmm_allocate_pages(1);

// 1MB aligned (buddy order 10)
uint64_t aligned_1mb = pmm_allocate(10);
```

### 3. Memory Cleanup

Always free allocated memory:

```c
uint64_t buffer = pmm_allocate_pages(16);
// ... use buffer ...
pmm_free_pages(buffer, 16);  // Must match original allocation
```

### 4. Zone Selection

Choose appropriate memory zones:

```c
// For DMA operations
uint64_t dma_buffer = vmm_alloc_from_zone(VM_ZONE_DMA, count);

// For general use
uint64_t normal_buffer = vmm_alloc_from_zone(VM_ZONE_NORMAL, count);
```

### 5. Monitor Fragmentation

Check fragmentation periodically:

```c
uint32_t frag = memory_get_fragmentation();
if (frag > 80) {
    serial_write("WARNING: High fragmentation\n");
    memory_dump_stats();
}
```

## Advanced Topics

### Page Table Manipulation

Manually map virtual to physical:

```c
// Map virtual 0x10000000 to physical 0x1000000 (4KB page)
struct page_table_entry_t pte = {
    .present = 1,
    .read_write = 1,
    .user = 0,           // Kernel only
    .write_through = 0,
    .cache_disabled = 0,
    .physical_address = 0x1000  // Physical 0x1000000
};

set_page_table_entry(virt_addr, &pte);
```

### Large Page Support

Use 2MB pages for large allocations:

```c
// Allocate 2MB block
uint64_t large_block = pmm_allocate(21);  // 2MB

// Map as single 2MB page
map_large_page(virt_addr, large_block, 2);
```

### Memory Protection

Set page protections:

```c
// Read-only page
mark_page_readonly(page_addr);

// No-execute page
mark_page_no_execute(page_addr);

// Kernel-only page
mark_page_kernel_only(page_addr);
```

## Troubleshooting

### Out of Memory

**Symptom:** `pmm_allocate()` returns 0

**Solutions:**
1. Check fragmentation with `memory_dump_stats()`
2. Free unused memory
3. Consider garbage collection
4. Increase available RAM

### Memory Corruption

**Symptom:** Data corruption in allocated blocks

**Solutions:**
1. Verify alignment of allocations
2. Check for buffer overflows
3. Use memory barriers for multi-processor systems
4. Enable memory validation in tests

### Slow Allocations

**Symptom:** Allocation takes too long

**Solutions:**
1. Check fragmentation percentage
2. Use appropriate order (powers of 2)
3. Pre-allocate large blocks if possible
4. Implement memory pooling

## Performance Characteristics

### Time Complexity

| Operation | Complexity | Notes |
|-----------|-----------|-------|
| Allocate (exact fit) | O(1) | Direct from freelist |
| Allocate (split) | O(log n) | Recursive splitting |
| Free (no coalesce) | O(1) | Direct to freelist |
| Free (coalesce) | O(log n) | Recursive coalescing |
| Page walk | O(1) | 4 memory lookups max |

### Space Overhead

- Buddy allocator: 8 bytes per block header
- Page tables: 8 bytes per entry × 512^3 entries = 1MB per page table tree
- Total overhead: ~1% for typical systems

## Testing

Run memory tests:

```bash
make test
```

Test coverage:
- Allocation and deallocation
- Buddy coalescing
- Page table creation
- Memory zone management
- Fragmentation tracking
- Large page support
- Memory protection

## References

- [Intel 64 Architecture Memory Management](https://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developers-system-programming-manual-325384.pdf)
- [Buddy Memory Allocation Algorithm](https://en.wikipedia.org/wiki/Buddy_memory_allocation)
- [Linux Memory Management](https://www.kernel.org/doc/html/latest/mm/)
- [x86-64 Paging](https://www.amd.com/en/support/tech-docs)
