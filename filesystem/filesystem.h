// SecureOS-64 Lightweight Filesystem
// FAT32-compatible filesystem implementation

#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include "types.h"

// ============================================================================
// Filesystem Constants
// ============================================================================

#define FS_MAGIC 0x53454355  // "SECU" in hex
#define FS_VERSION 1
#define MAX_INODES 4096
#define MAX_FILES_PER_DIR 512
#define MAX_FILENAME 256
#define MAX_PATH_LENGTH 4096

// Block and sector sizes
#define SECTOR_SIZE 512
#define BLOCK_SIZE 4096
#define BLOCK_SIZE_LOG2 12

// Directory entry size
#define DIRENT_SIZE 256

// ============================================================================
// Inode Structure (Enhanced)
// ============================================================================

enum inode_type {
    INODE_TYPE_REGULAR = 1,
    INODE_TYPE_DIRECTORY = 2,
    INODE_TYPE_SYMLINK = 3,
    INODE_TYPE_DEVICE = 4
};

struct inode {
    uint32_t ino;                    // Inode number
    enum inode_type type;            // File type
    uint32_t mode;                   // File mode (permissions)
    uint32_t uid;                    // User ID
    uint32_t gid;                    // Group ID
    uint64_t size;                   // File size in bytes
    uint64_t created;                // Creation timestamp
    uint64_t modified;               // Modification timestamp
    uint64_t accessed;               // Access timestamp
    uint32_t hard_links;             // Hard link count
    
    // Block pointers (direct + indirect)
    uint32_t direct_blocks[12];      // Direct block pointers
    uint32_t single_indirect;        // Single indirect block
    uint32_t double_indirect;        // Double indirect block
    uint32_t triple_indirect;        // Triple indirect block
    
    // Additional fields
    uint32_t block_count;            // Number of allocated blocks
    uint32_t flags;                  // Inode flags
    uint32_t checksum;               // Inode checksum (for integrity)
    
    // Reserved for future use
    uint32_t reserved[4];
} __attribute__((packed));

// ============================================================================
// Superblock Structure
// ============================================================================

struct superblock {
    uint32_t magic;                  // Filesystem magic (0x53454355)
    uint32_t version;                // Filesystem version
    uint32_t block_size;             // Block size (4096)
    uint32_t total_blocks;           // Total number of blocks
    uint32_t free_blocks;            // Free blocks available
    
    // Inode information
    uint32_t total_inodes;           // Total inode count
    uint32_t free_inodes;            // Free inodes available
    uint32_t inode_size;             // Size of inode structure
    
    // Filesystem info
    uint64_t creation_time;          // Creation timestamp
    uint64_t last_mount_time;        // Last mount time
    uint32_t mount_count;            // Number of mounts
    uint32_t max_mounts;             // Max mounts before fsck
    
    // Flags and features
    uint32_t flags;                  // Filesystem flags
    uint32_t features;               // Optional features
    
    // Root inode
    uint32_t root_inode;             // Root directory inode (usually 2)
    
    // Journal information (for future)
    uint32_t journal_inode;          // Journal inode number
    uint64_t journal_size;           // Journal size in blocks
    
    // Reserved
    uint32_t reserved[16];
} __attribute__((packed));

// ============================================================================
// Directory Entry Structure
// ============================================================================

struct directory_entry {
    uint32_t inode;                  // Inode number
    uint16_t rec_len;                // Record length
    uint8_t name_len;                // Name length
    uint8_t type;                    // Entry type
    char name[MAX_FILENAME];         // Filename (variable length)
} __attribute__((packed));

// ============================================================================
// Block Bitmap and Inode Bitmap
// ============================================================================

struct block_group {
    uint32_t block_bitmap;           // Block bitmap block number
    uint32_t inode_bitmap;           // Inode bitmap block number
    uint32_t inode_table;            // Inode table block number
    uint32_t free_blocks;            // Free blocks in group
    uint32_t free_inodes;            // Free inodes in group
    uint32_t dirs;                   // Number of directories
};

// ============================================================================
// Journal Entry (for future crash recovery)
// ============================================================================

struct journal_entry {
    uint32_t magic;                  // Journal magic
    uint32_t sequence;               // Journal sequence number
    uint64_t timestamp;              // Entry timestamp
    uint32_t type;                   // Entry type
    uint32_t flags;                  // Entry flags
    uint32_t inode;                  // Associated inode
    uint32_t block;                  // Associated block
    
    // Operation details
    uint8_t data[512];               // Variable-sized data
};

// ============================================================================
// File Handle Structure
// ============================================================================

struct file_handle {
    uint32_t inode_num;              // Inode number
    struct inode *inode;             // Inode pointer
    uint64_t position;               // Current file position
    uint32_t flags;                  // Open flags (read, write, append)
    uint32_t mode;                   // File mode at open time
};

// File open flags
#define FILE_FLAG_READ   0x01
#define FILE_FLAG_WRITE  0x02
#define FILE_FLAG_APPEND 0x04
#define FILE_FLAG_CREATE 0x08
#define FILE_FLAG_TRUNC  0x10

// ============================================================================
// Filesystem Interface
// ============================================================================

// Superblock operations
int fs_init(void);
int fs_format(uint32_t total_blocks);
int fs_mount(const char *device);
int fs_unmount(void);

// File operations
int fs_open(const char *path, int flags);
int fs_close(int fd);
int fs_read(int fd, void *buffer, size_t count);
int fs_write(int fd, const void *buffer, size_t count);
int fs_seek(int fd, int64_t offset, int whence);

// Directory operations
int fs_mkdir(const char *path);
int fs_rmdir(const char *path);
int fs_listdir(const char *path, struct directory_entry *entries, uint32_t max);

// File/Directory operations
int fs_stat(const char *path, struct inode *inode);
int fs_delete(const char *path);
int fs_rename(const char *old_path, const char *new_path);

// Inode operations
struct inode *fs_inode_get(uint32_t inode_num);
int fs_inode_put(struct inode *inode);
int fs_inode_create(enum inode_type type, uint32_t mode);
int fs_inode_delete(uint32_t inode_num);

// Block operations
uint32_t fs_block_allocate(void);
int fs_block_free(uint32_t block_num);
int fs_block_read(uint32_t block_num, void *buffer);
int fs_block_write(uint32_t block_num, const void *buffer);

// Utility operations
int fs_check(void);               // Filesystem check
int fs_defrag(void);              // Defragmentation
uint64_t fs_get_free_space(void);  // Get free space
uint64_t fs_get_total_space(void); // Get total space

#endif // FILESYSTEM_H
