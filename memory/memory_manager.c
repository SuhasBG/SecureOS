// SecureOS-64 Enhanced Memory Management Implementation
// Support for 1GB+ RAM systems

#include "memory_manager.h"
#include "kernel.h"

// ============================================================================
// Global Memory Management State
// ============================================================================

static struct pmm_manager g_pmm = {0};
static struct vm_manager g_vmm = {0};
static struct buddy_allocator g_buddy_alloc = {0};

// ============================================================================
// Memory Initialization
// ============================================================================

int memory_manager_init(uint64_t ram_size) {
    serial_write("[MEMORY] Initializing memory manager...\n");
    
    if (ram_size < MIN_RAM_SIZE) {
        serial_write("[MEMORY] ERROR: Insufficient RAM\n");
        return -1;
    }
    
    serial_write("[MEMORY] Detected RAM: ");
    char buf[32];
    uint64_t gb = ram_size / (1024 * 1024 * 1024);
    itoa(gb, buf, 10);
    serial_write(buf);
    serial_write("GB\n");
    
    // Initialize physical memory manager
    physical_memory_detect();
    
    // Initialize virtual memory system
    virtual_memory_init();
    
    // Initialize buddy allocator
    buddy_allocator_init(&g_buddy_alloc, ram_size);
    
    serial_write("[MEMORY] Memory manager initialized\n");
    return 0;
}

int buddy_allocator_init(struct buddy_allocator *alloc, uint64_t size) {
    alloc->total_memory = size;
    alloc->free_memory = size;
    alloc->allocations = 0;
    alloc->fragmentations = 0;
    
    // Initialize free lists
    for (int i = 0; i < BUDDY_NUM_ORDERS; i++) {
        alloc->free_lists[i] = NULL;
    }
    
    // Add initial largest block to free list
    uint32_t max_order = BUDDY_MAX_ORDER;
    if (size < (1ULL << max_order)) {
        // Find appropriate order for size
        uint32_t order = BUDDY_MIN_ORDER;
        while ((1ULL << order) < size && order < BUDDY_MAX_ORDER) {
            order++;
        }
        max_order = order;
    }
    
    // Create initial block
    struct buddy_block *block = (struct buddy_block *)0x400000;  // Temporary location
    block->order = max_order;
    block->state = BLOCK_FREE;
    block->next = NULL;
    block->prev = NULL;
    
    alloc->free_lists[max_order] = block;
    
    serial_write("[MEMORY] Buddy allocator initialized (");
    itoa(max_order, buf, 10);
    serial_write(buf);
    serial_write(" orders)\n");
    
    return 0;
}

int virtual_memory_init(void) {
    serial_write("[MEMORY] Initializing virtual memory...\n");
    
    // Setup memory zones
    // Zone 0: DMA (0-16MB)
    g_vmm.zones[0].type = VM_ZONE_DMA;
    g_vmm.zones[0].start_pfn = 0;
    g_vmm.zones[0].end_pfn = (16 * 1024 * 1024) / PAGE_SIZE_4K;
    g_vmm.zones[0].free_pages = g_vmm.zones[0].end_pfn;
    g_vmm.num_zones = 1;
    
    // Zone 1: Normal (16MB - 1GB)
    g_vmm.zones[1].type = VM_ZONE_NORMAL;
    g_vmm.zones[1].start_pfn = (16 * 1024 * 1024) / PAGE_SIZE_4K;
    g_vmm.zones[1].end_pfn = (1024 * 1024 * 1024) / PAGE_SIZE_4K;
    g_vmm.zones[1].free_pages = g_vmm.zones[1].end_pfn - g_vmm.zones[1].start_pfn;
    g_vmm.num_zones = 2;
    
    // Zone 2: High (> 1GB) - for systems with more RAM
    g_vmm.zones[2].type = VM_ZONE_HIGHMEM;
    g_vmm.zones[2].start_pfn = (1024 * 1024 * 1024) / PAGE_SIZE_4K;
    g_vmm.zones[2].end_pfn = (256 * 1024 * 1024 * 1024) / PAGE_SIZE_4K;
    g_vmm.zones[2].free_pages = g_vmm.zones[2].end_pfn - g_vmm.zones[2].start_pfn;
    g_vmm.num_zones = 3;
    
    serial_write("[MEMORY] Virtual memory zones configured\n");
    return 0;
}

int physical_memory_detect(void) {
    serial_write("[MEMORY] Detecting physical memory layout...\n");
    
    // In real implementation, would use E820 BIOS calls or ACPI
    // For now, use simulated memory layout
    
    // Region 0: Conventional memory (0 - 640KB)
    g_pmm.regions[0].start_addr = 0;
    g_pmm.regions[0].end_addr = 640 * 1024;
    g_pmm.regions[0].type = 1;  // RAM
    
    // Region 1: Extended memory (1MB - 1GB+)
    g_pmm.regions[1].start_addr = 1024 * 1024;
    g_pmm.regions[1].end_addr = 1024 * 1024 * 1024;  // Minimum 1GB
    g_pmm.regions[1].type = 1;  // RAM
    
    g_pmm.num_regions = 2;
    g_pmm.total_ram = g_pmm.regions[1].end_addr - g_pmm.regions[1].start_addr;
    g_pmm.available_ram = g_pmm.total_ram;
    
    return 0;
}

// ============================================================================
// Physical Memory Allocation
// ============================================================================

uint64_t pmm_allocate(uint32_t order) {
    if (order < BUDDY_MIN_ORDER || order > BUDDY_MAX_ORDER) {
        return 0;
    }
    
    return buddy_alloc(&g_buddy_alloc, order);
}

uint64_t pmm_allocate_pages(uint32_t count) {
    if (count == 0) return 0;
    
    // Convert page count to order
    uint32_t order = BUDDY_MIN_ORDER;
    uint64_t block_size = (1ULL << order);
    
    while (block_size < (count * PAGE_SIZE_4K) && order < BUDDY_MAX_ORDER) {
        order++;
        block_size = (1ULL << order);
    }
    
    return pmm_allocate(order);
}

int pmm_free(uint64_t addr, uint32_t order) {
    if (addr == 0 || order < BUDDY_MIN_ORDER || order > BUDDY_MAX_ORDER) {
        return -1;
    }
    
    return buddy_free(&g_buddy_alloc, addr, order);
}

int pmm_free_pages(uint64_t addr, uint32_t count) {
    if (count == 0) return -1;
    
    // Convert page count to order
    uint32_t order = BUDDY_MIN_ORDER;
    uint64_t block_size = (1ULL << order);
    
    while (block_size < (count * PAGE_SIZE_4K) && order < BUDDY_MAX_ORDER) {
        order++;
        block_size = (1ULL << order);
    }
    
    return pmm_free(addr, order);
}

// ============================================================================
// Buddy Allocator Operations
// ============================================================================

uint64_t buddy_alloc(struct buddy_allocator *alloc, uint32_t order) {
    if (order > BUDDY_MAX_ORDER || order < BUDDY_MIN_ORDER) {
        return 0;
    }
    
    // Try to find free block at this order
    if (alloc->free_lists[order] != NULL) {
        struct buddy_block *block = alloc->free_lists[order];
        
        // Remove from free list
        if (block->next) block->next->prev = block->prev;
        if (block->prev) block->prev->next = block->next;
        if (alloc->free_lists[order] == block) {
            alloc->free_lists[order] = block->next;
        }
        
        block->state = BLOCK_ALLOCATED;
        alloc->allocations++;
        alloc->free_memory -= (1ULL << order);
        
        return (uint64_t)block;
    }
    
    // Try higher order and split
    if (order < BUDDY_MAX_ORDER) {
        uint64_t block = buddy_alloc(alloc, order + 1);
        if (block) {
            // Split block in half
            uint64_t buddy = block + (1ULL << order);
            
            // Add buddy to free list
            struct buddy_block *buddy_block = (struct buddy_block *)buddy;
            buddy_block->order = order;
            buddy_block->state = BLOCK_FREE;
            buddy_block->next = alloc->free_lists[order];
            buddy_block->prev = NULL;
            if (buddy_block->next) {
                buddy_block->next->prev = buddy_block;
            }
            alloc->free_lists[order] = buddy_block;
            
            return block;
        }
    }
    
    return 0;  // Allocation failed
}

int buddy_free(struct buddy_allocator *alloc, uint64_t addr, uint32_t order) {
    if (addr == 0 || order > BUDDY_MAX_ORDER || order < BUDDY_MIN_ORDER) {
        return -1;
    }
    
    struct buddy_block *block = (struct buddy_block *)addr;
    
    if (block->state != BLOCK_ALLOCATED) {
        return -1;
    }
    
    block->state = BLOCK_FREE;
    alloc->allocations--;
    alloc->free_memory += (1ULL << order);
    
    // Try coalescing with buddy
    buddy_coalesce(alloc, addr, order);
    
    return 0;
}

void buddy_coalesce(struct buddy_allocator *alloc, uint64_t addr, uint32_t order) {
    if (order >= BUDDY_MAX_ORDER) {
        // Add to free list at this order
        struct buddy_block *block = (struct buddy_block *)addr;
        block->next = alloc->free_lists[order];
        block->prev = NULL;
        if (block->next) {
            block->next->prev = block;
        }
        alloc->free_lists[order] = block;
        return;
    }
    
    // Find buddy
    uint64_t buddy_addr = addr ^ (1ULL << order);
    struct buddy_block *buddy = (struct buddy_block *)buddy_addr;
    
    // Check if buddy is free
    if (buddy->order == order && buddy->state == BLOCK_FREE) {
        // Remove buddy from free list
        if (buddy->next) buddy->next->prev = buddy->prev;
        if (buddy->prev) buddy->prev->next = buddy->next;
        if (alloc->free_lists[order] == buddy) {
            alloc->free_lists[order] = buddy->next;
        }
        
        // Merge blocks
        uint64_t merged_addr = (addr < buddy_addr) ? addr : buddy_addr;
        struct buddy_block *merged = (struct buddy_block *)merged_addr;
        merged->order = order + 1;
        merged->state = BLOCK_FREE;
        
        // Recursively coalesce
        buddy_coalesce(alloc, merged_addr, order + 1);
    } else {
        // Cannot coalesce, add to free list
        struct buddy_block *block = (struct buddy_block *)addr;
        block->next = alloc->free_lists[order];
        block->prev = NULL;
        if (block->next) {
            block->next->prev = block;
        }
        alloc->free_lists[order] = block;
    }
}

int buddy_is_available(struct buddy_allocator *alloc, uint32_t order) {
    return alloc->free_lists[order] != NULL || order < BUDDY_MAX_ORDER;
}

// ============================================================================
// Virtual Memory Operations
// ============================================================================

uint64_t vmm_allocate(uint32_t order) {
    if (order < BUDDY_MIN_ORDER || order > BUDDY_MAX_ORDER) {
        return 0;
    }
    
    // Allocate from normal zone first
    struct vm_zone *zone = vmm_find_zone(VM_ZONE_NORMAL);
    if (zone && zone->free_pages > 0) {
        return vmm_alloc_from_zone(VM_ZONE_NORMAL, (1ULL << order) / PAGE_SIZE_4K);
    }
    
    // Try high memory zone
    zone = vmm_find_zone(VM_ZONE_HIGHMEM);
    if (zone && zone->free_pages > 0) {
        return vmm_alloc_from_zone(VM_ZONE_HIGHMEM, (1ULL << order) / PAGE_SIZE_4K);
    }
    
    return 0;
}

uint64_t vmm_allocate_pages(uint32_t count) {
    if (count == 0) return 0;
    
    // Try normal zone first
    struct vm_zone *zone = vmm_find_zone(VM_ZONE_NORMAL);
    if (zone && zone->free_pages >= count) {
        return vmm_alloc_from_zone(VM_ZONE_NORMAL, count);
    }
    
    // Try high memory zone
    zone = vmm_find_zone(VM_ZONE_HIGHMEM);
    if (zone && zone->free_pages >= count) {
        return vmm_alloc_from_zone(VM_ZONE_HIGHMEM, count);
    }
    
    return 0;
}

struct vm_zone *vmm_find_zone(enum vm_zone_type type) {
    for (uint32_t i = 0; i < g_vmm.num_zones; i++) {
        if (g_vmm.zones[i].type == type) {
            return &g_vmm.zones[i];
        }
    }
    return NULL;
}

uint64_t vmm_alloc_from_zone(enum vm_zone_type type, uint32_t count) {
    struct vm_zone *zone = vmm_find_zone(type);
    if (!zone || zone->free_pages < count) {
        return 0;
    }
    
    uint64_t pfn = zone->start_pfn;
    zone->start_pfn += count;
    zone->free_pages -= count;
    g_vmm.free_pages -= count;
    
    return pfn * PAGE_SIZE_4K;
}

// ============================================================================
// Memory Statistics
// ============================================================================

uint64_t memory_get_total(void) {
    return g_buddy_alloc.total_memory;
}

uint64_t memory_get_free(void) {
    return g_buddy_alloc.free_memory;
}

uint64_t memory_get_used(void) {
    return g_buddy_alloc.total_memory - g_buddy_alloc.free_memory;
}

uint32_t memory_get_fragmentation(void) {
    return (g_buddy_alloc.fragmentations * 100) / (g_buddy_alloc.allocations + 1);
}

// ============================================================================
// Debug Functions
// ============================================================================

void memory_dump_stats(void) {
    serial_write("[MEMORY] Memory Statistics:\n");
    
    char buf[32];
    serial_write("  Total: ");
    itoa(memory_get_total() / (1024 * 1024), buf, 10);
    serial_write(buf);
    serial_write(" MB\n");
    
    serial_write("  Used: ");
    itoa(memory_get_used() / (1024 * 1024), buf, 10);
    serial_write(buf);
    serial_write(" MB\n");
    
    serial_write("  Free: ");
    itoa(memory_get_free() / (1024 * 1024), buf, 10);
    serial_write(buf);
    serial_write(" MB\n");
    
    serial_write("  Fragmentation: ");
    itoa(memory_get_fragmentation(), buf, 10);
    serial_write(buf);
    serial_write("%\n");
}

void memory_dump_zones(void) {
    serial_write("[MEMORY] Memory Zones:\n");
    
    for (uint32_t i = 0; i < g_vmm.num_zones; i++) {
        struct vm_zone *zone = &g_vmm.zones[i];
        const char *type = (zone->type == VM_ZONE_DMA) ? "DMA" :
                          (zone->type == VM_ZONE_NORMAL) ? "NORMAL" :
                          "HIGHMEM";
        
        serial_write("  Zone ");
        char buf[32];
        itoa(i, buf, 10);
        serial_write(buf);
        serial_write(" (");
        serial_write(type);
        serial_write("): ");
        itoa(zone->free_pages, buf, 10);
        serial_write(buf);
        serial_write(" free pages\n");
    }
}

void buddy_dump_freelist(struct buddy_allocator *alloc) {
    serial_write("[MEMORY] Buddy Freelist:\n");
    
    for (uint32_t order = BUDDY_MIN_ORDER; order <= BUDDY_MAX_ORDER; order++) {
        uint32_t count = 0;
        struct buddy_block *block = alloc->free_lists[order];
        
        while (block) {
            count++;
            block = block->next;
        }
        
        if (count > 0) {
            char buf[32];
            serial_write("  Order ");
            itoa(order, buf, 10);
            serial_write(buf);
            serial_write(" (");
            itoa((1ULL << order) / (1024 * 1024), buf, 10);
            serial_write(buf);
            serial_write(" MB): ");
            itoa(count, buf, 10);
            serial_write(buf);
            serial_write(" blocks\n");
        }
    }
}
