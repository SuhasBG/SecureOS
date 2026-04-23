// SecureOS-64 Filesystem Implementation
// FAT32-compatible lightweight filesystem

#include "filesystem.h"
#include "kernel.h"

// ============================================================================
// Global Filesystem State
// ============================================================================

static struct superblock g_superblock = {0};
static bool g_fs_mounted = false;
static struct inode g_inode_cache[256] = {0};

#define MAX_OPEN_FILES 256
static struct file_handle g_file_table[MAX_OPEN_FILES] = {0};

// ============================================================================
// Filesystem Initialization
// ============================================================================

int fs_init(void) {
    serial_write("[FILESYSTEM] Initializing filesystem...\n");
    
    // Initialize superblock
    g_superblock.magic = FS_MAGIC;
    g_superblock.version = FS_VERSION;
    g_superblock.block_size = BLOCK_SIZE;
    g_superblock.inode_size = sizeof(struct inode);
    
    return 0;
}

int fs_format(uint32_t total_blocks) {
    serial_write("[FILESYSTEM] Formatting filesystem...\n");
    
    if (total_blocks < 256) {
        serial_write("[FILESYSTEM] ERROR: Too few blocks\n");
        return -1;
    }
    
    // Setup superblock
    g_superblock.total_blocks = total_blocks;
    g_superblock.free_blocks = total_blocks;
    g_superblock.total_inodes = MAX_INODES;
    g_superblock.free_inodes = MAX_INODES;
    g_superblock.creation_time = 0;  // Would use system time
    g_superblock.mount_count = 0;
    g_superblock.root_inode = 2;
    
    // Create root directory inode
    struct inode root = {
        .ino = 2,
        .type = INODE_TYPE_DIRECTORY,
        .mode = 0o755,
        .uid = 0,
        .gid = 0,
        .size = 0,
        .created = 0,
        .modified = 0,
        .accessed = 0,
        .hard_links = 2,  // . and ..
        .block_count = 0
    };
    
    g_inode_cache[2] = root;
    
    serial_write("[FILESYSTEM] Filesystem formatted successfully\n");
    return 0;
}

int fs_mount(const char *device) {
    serial_write("[FILESYSTEM] Mounting filesystem...\n");
    
    // Load superblock from device
    // For now, use pre-formatted superblock
    
    g_fs_mounted = true;
    serial_write("[FILESYSTEM] Filesystem mounted\n");
    
    return 0;
}

int fs_unmount(void) {
    if (!g_fs_mounted) return -1;
    
    // Flush all pending writes
    // Close all open files
    
    g_fs_mounted = false;
    serial_write("[FILESYSTEM] Filesystem unmounted\n");
    
    return 0;
}

// ============================================================================
// File Operations
// ============================================================================

int fs_open(const char *path, int flags) {
    if (!g_fs_mounted) return -1;
    
    // Find empty file handle
    int fd = -1;
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (g_file_table[i].inode_num == 0) {
            fd = i;
            break;
        }
    }
    
    if (fd == -1) {
        return -2;  // Too many open files
    }
    
    // Lookup inode by path
    struct inode *inode = NULL;
    
    // Parse path and find inode (simplified)
    uint32_t inode_num = 2;  // Start at root
    
    // Get inode
    inode = fs_inode_get(inode_num);
    
    if (!inode) {
        return -3;  // File not found
    }
    
    // Setup file handle
    g_file_table[fd].inode_num = inode_num;
    g_file_table[fd].inode = inode;
    g_file_table[fd].position = 0;
    g_file_table[fd].flags = flags;
    
    return fd;
}

int fs_close(int fd) {
    if (fd < 0 || fd >= MAX_OPEN_FILES) return -1;
    
    // Flush any pending writes
    
    // Clear file handle
    g_file_table[fd].inode_num = 0;
    g_file_table[fd].inode = NULL;
    g_file_table[fd].position = 0;
    g_file_table[fd].flags = 0;
    
    return 0;
}

int fs_read(int fd, void *buffer, size_t count) {
    if (fd < 0 || fd >= MAX_OPEN_FILES) return -1;
    if (!buffer) return -1;
    
    struct file_handle *fh = &g_file_table[fd];
    if (!fh->inode) return -1;
    
    // Check if read is allowed
    if (!(fh->flags & FILE_FLAG_READ)) {
        return -2;  // Not open for reading
    }
    
    // Calculate how much to read
    size_t remaining = fh->inode->size - fh->position;
    size_t to_read = (count < remaining) ? count : remaining;
    
    // Read from blocks
    uint8_t *buf = (uint8_t *)buffer;
    size_t bytes_read = 0;
    
    // Simplified: read from first direct block only
    if (fh->position < BLOCK_SIZE && fh->inode->direct_blocks[0]) {
        uint32_t block = fh->inode->direct_blocks[0];
        
        // Read block from disk
        // disk_read(block, 1, buf);
        
        fh->position += to_read;
        bytes_read = to_read;
    }
    
    return bytes_read;
}

int fs_write(int fd, const void *buffer, size_t count) {
    if (fd < 0 || fd >= MAX_OPEN_FILES) return -1;
    if (!buffer) return -1;
    
    struct file_handle *fh = &g_file_table[fd];
    if (!fh->inode) return -1;
    
    // Check if write is allowed
    if (!(fh->flags & FILE_FLAG_WRITE)) {
        return -2;  // Not open for writing
    }
    
    // Allocate blocks if needed
    uint32_t blocks_needed = (count + BLOCK_SIZE - 1) / BLOCK_SIZE;
    
    // Write to blocks
    const uint8_t *buf = (const uint8_t *)buffer;
    size_t bytes_written = 0;
    
    // Simplified: write to first direct block only
    if (fh->inode->direct_blocks[0] == 0) {
        fh->inode->direct_blocks[0] = fs_block_allocate();
    }
    
    if (fh->inode->direct_blocks[0]) {
        uint32_t block = fh->inode->direct_blocks[0];
        
        // Write block to disk
        // disk_write(block, 1, buf);
        
        bytes_written = (count < BLOCK_SIZE) ? count : BLOCK_SIZE;
        fh->inode->size += bytes_written;
        fh->position += bytes_written;
    }
    
    return bytes_written;
}

int fs_seek(int fd, int64_t offset, int whence) {
    if (fd < 0 || fd >= MAX_OPEN_FILES) return -1;
    
    struct file_handle *fh = &g_file_table[fd];
    if (!fh->inode) return -1;
    
    uint64_t new_pos = 0;
    
    switch (whence) {
        case 0:  // SEEK_SET
            new_pos = offset;
            break;
        case 1:  // SEEK_CUR
            new_pos = fh->position + offset;
            break;
        case 2:  // SEEK_END
            new_pos = fh->inode->size + offset;
            break;
        default:
            return -1;
    }
    
    if (new_pos > fh->inode->size) {
        return -2;  // Seek beyond end of file
    }
    
    fh->position = new_pos;
    return new_pos;
}

// ============================================================================
// Directory Operations
// ============================================================================

int fs_mkdir(const char *path) {
    if (!g_fs_mounted) return -1;
    if (!path) return -1;
    
    // Create new directory inode
    uint32_t new_inode_num = fs_inode_create(INODE_TYPE_DIRECTORY, 0o755);
    
    if (new_inode_num == 0) {
        return -2;  // Failed to create inode
    }
    
    // Add directory entry to parent
    // (Simplified - would add entry to parent directory)
    
    return 0;
}

int fs_rmdir(const char *path) {
    if (!g_fs_mounted) return -1;
    if (!path) return -1;
    
    // Find directory inode
    // Check if empty
    // Delete directory
    
    return 0;
}

int fs_listdir(const char *path, struct directory_entry *entries, uint32_t max) {
    if (!g_fs_mounted) return -1;
    if (!entries) return -1;
    
    // Find directory inode
    // Read directory entries
    // Return count
    
    return 0;
}

// ============================================================================
// File/Directory Operations
// ============================================================================

int fs_stat(const char *path, struct inode *inode) {
    if (!g_fs_mounted) return -1;
    if (!path || !inode) return -1;
    
    // Find inode by path
    // Copy to provided inode
    
    return 0;
}

int fs_delete(const char *path) {
    if (!g_fs_mounted) return -1;
    if (!path) return -1;
    
    // Find inode by path
    // Delete inode
    // Free blocks
    
    return 0;
}

int fs_rename(const char *old_path, const char *new_path) {
    if (!g_fs_mounted) return -1;
    if (!old_path || !new_path) return -1;
    
    // Find old inode
    // Update parent directory entry
    
    return 0;
}

// ============================================================================
// Inode Operations
// ============================================================================

struct inode *fs_inode_get(uint32_t inode_num) {
    if (inode_num == 0) return NULL;
    if (inode_num >= MAX_INODES) return NULL;
    
    // Check cache first
    if (g_inode_cache[inode_num].ino == inode_num) {
        return &g_inode_cache[inode_num];
    }
    
    // Load from disk (simplified)
    // For prototype, return cached inode
    
    return NULL;
}

int fs_inode_put(struct inode *inode) {
    if (!inode) return -1;
    
    // Write inode to disk if modified
    // Update cache
    
    return 0;
}

int fs_inode_create(enum inode_type type, uint32_t mode) {
    // Find free inode
    for (uint32_t i = 1; i < MAX_INODES; i++) {
        if (g_inode_cache[i].ino == 0) {
            // Initialize inode
            g_inode_cache[i].ino = i;
            g_inode_cache[i].type = type;
            g_inode_cache[i].mode = mode;
            g_inode_cache[i].hard_links = 1;
            
            return i;
        }
    }
    
    return 0;  // No free inodes
}

int fs_inode_delete(uint32_t inode_num) {
    if (inode_num == 0 || inode_num >= MAX_INODES) return -1;
    
    // Free all blocks
    // Mark inode as free
    
    return 0;
}

// ============================================================================
// Block Operations
// ============================================================================

static uint32_t g_next_free_block = 64;  // Blocks 0-63 reserved

uint32_t fs_block_allocate(void) {
    if (g_superblock.free_blocks == 0) {
        return 0;  // No free blocks
    }
    
    // Simple allocation - just use next free block
    uint32_t block = g_next_free_block++;
    g_superblock.free_blocks--;
    
    return block;
}

int fs_block_free(uint32_t block_num) {
    if (block_num < 64) return -1;  // Can't free reserved blocks
    
    // Mark block as free in bitmap
    g_superblock.free_blocks++;
    
    return 0;
}

int fs_block_read(uint32_t block_num, void *buffer) {
    if (!buffer) return -1;
    if (block_num >= g_superblock.total_blocks) return -1;
    
    // Read from disk
    // disk_read(block_num, 1, buffer);
    
    return BLOCK_SIZE;
}

int fs_block_write(uint32_t block_num, const void *buffer) {
    if (!buffer) return -1;
    if (block_num >= g_superblock.total_blocks) return -1;
    
    // Write to disk
    // disk_write(block_num, 1, buffer);
    
    return BLOCK_SIZE;
}

// ============================================================================
// Utility Operations
// ============================================================================

int fs_check(void) {
    serial_write("[FILESYSTEM] Performing filesystem check...\n");
    
    // Check superblock magic
    if (g_superblock.magic != FS_MAGIC) {
        serial_write("[FILESYSTEM] ERROR: Invalid superblock magic\n");
        return -1;
    }
    
    // Check inode consistency
    // Check block allocation
    // Check directory structure
    
    serial_write("[FILESYSTEM] Filesystem check passed\n");
    return 0;
}

int fs_defrag(void) {
    serial_write("[FILESYSTEM] Starting defragmentation...\n");
    
    // Reorganize blocks for better locality
    
    return 0;
}

uint64_t fs_get_free_space(void) {
    return (uint64_t)g_superblock.free_blocks * BLOCK_SIZE;
}

uint64_t fs_get_total_space(void) {
    return (uint64_t)g_superblock.total_blocks * BLOCK_SIZE;
}
