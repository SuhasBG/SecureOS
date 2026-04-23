# SecureOS-64 Filesystem API Documentation

## Overview

SecureOS-64 implements a lightweight, robust FAT32-compatible filesystem optimized for embedded and real-time systems. The filesystem provides POSIX-like interfaces for file and directory operations while maintaining efficiency on systems with minimal RAM.

## Architecture

### Key Features

- **FAT32 Compatibility:** Can read/write FAT32 filesystems created on Windows/Linux
- **Efficient Cluster Management:** Buddy allocator for cluster allocation
- **Permission System:** Unix-style read/write/execute permissions
- **Large File Support:** Supports files up to 4GB
- **Directory Navigation:** Full directory traversal and creation/deletion
- **Timestamp Tracking:** File creation, modification, and access times

### Filesystem Layout

```
Boot Sector (512 bytes)
├── BPB (BIOS Parameter Block)
├── Filesystem signature
└── Partition table

FAT Table
├── FAT Primary (backup at offset)
└── FAT Entries (12/16/32-bit cluster pointers)

Root Directory
├── Directory entries
├── File metadata
└── Timestamps

Data Area
├── Clusters for file data
└── Allocatable space
```

## Core Structures

### Superblock

The superblock contains filesystem metadata:

```c
struct superblock_t {
    uint8_t jmp_boot[3];              // Jump instruction
    uint8_t oem_name[8];              // OEM name
    uint16_t bytes_per_sector;        // Bytes per sector (default 512)
    uint8_t sectors_per_cluster;      // Sectors per cluster
    uint16_t reserved_sectors;        // Reserved sectors before FAT
    uint8_t num_fats;                 // Number of FAT tables
    uint16_t root_entries;            // Root directory entries (max 65536)
    uint16_t total_sectors_small;     // Total sectors (for small drives)
    uint8_t media_descriptor;         // Media type
    uint16_t sectors_per_fat;         // Sectors per FAT
    
    // FAT32 specific
    uint32_t total_sectors;           // Total sectors
    uint32_t sectors_per_fat_32;      // FAT size in sectors
    uint32_t root_cluster;            // Root directory cluster
    
    // Filesystem info
    uint32_t free_clusters;           // Free cluster count
    uint32_t next_free_cluster;       // Hint for next free cluster
    uint32_t cluster_size;            // Computed cluster size
};
```

### Inode Structure

Represents file/directory metadata:

```c
struct inode_t {
    uint32_t inode_number;            // Unique inode identifier
    uint32_t size;                    // File size in bytes
    uint16_t permissions;             // Unix-style permissions (rwxrwxrwx)
    uint16_t owner_uid;               // Owner user ID
    uint16_t group_gid;               // Owner group ID
    uint32_t created_time;            // Creation time (Unix timestamp)
    uint32_t modified_time;           // Last modification time
    uint32_t accessed_time;           // Last access time
    uint32_t start_cluster;           // First data cluster
    uint8_t type;                     // File type (regular, directory, symlink)
    uint8_t flags;                    // File flags (hidden, system, archive)
    uint16_t hard_links;              // Hard link count
    uint32_t block_count;             // Number of allocated clusters
};
```

### Directory Entry

Single entry in a directory:

```c
struct directory_entry_t {
    char filename[256];               // File name (null-terminated)
    uint32_t inode_number;            // Inode reference
    uint8_t type;                     // Entry type (file, directory, symlink)
    uint16_t permissions;             // File permissions
    uint32_t size;                    // File size
    uint32_t created_time;            // Creation time
    uint32_t modified_time;           // Modification time
    uint32_t accessed_time;           // Access time
};
```

### File Structure

Runtime file handle:

```c
struct file_t {
    uint32_t inode_number;            // Associated inode
    uint32_t offset;                  // Current read/write position
    uint32_t flags;                   // Open flags
    uint32_t current_cluster;         // Current cluster in FAT chain
    uint32_t cluster_offset;          // Offset within cluster
    struct inode_t *inode;            // Pointer to inode
};
```

## File Operations

### Opening Files

Open or create a file:

```c
struct file_t *fs_open(const char *path, uint32_t flags);
```

**Parameters:**
- `path`: Absolute file path (e.g., "/home/user/file.txt")
- `flags`: Open flags:
  - `FS_READ`: Open for reading
  - `FS_WRITE`: Open for writing
  - `FS_CREATE`: Create if doesn't exist
  - `FS_APPEND`: Append to end
  - `FS_TRUNCATE`: Truncate to zero

**Returns:**
- Valid file handle on success
- `NULL` on failure (permission denied, not found, etc.)

**Example:**
```c
// Open existing file for reading
struct file_t *f = fs_open("/etc/config.txt", FS_READ);
if (f == NULL) {
    serial_write("File not found\n");
    return -1;
}

// Create new file for writing
struct file_t *f = fs_open("/var/log.txt", FS_CREATE | FS_WRITE);

// Open for appending
struct file_t *f = fs_open("/var/log.txt", FS_APPEND);
```

### Reading Files

Read data from an open file:

```c
uint32_t fs_read(struct file_t *file, void *buffer, uint32_t size);
```

**Parameters:**
- `file`: Open file handle
- `buffer`: Destination buffer
- `size`: Number of bytes to read

**Returns:**
- Number of bytes actually read (may be less than `size` at EOF)
- `0` at end of file
- Negative value on error

**Example:**
```c
uint8_t buffer[512];
struct file_t *f = fs_open("/data.bin", FS_READ);

uint32_t bytes_read = fs_read(f, buffer, 512);
if (bytes_read > 0) {
    serial_printf("Read %d bytes\n", bytes_read);
}
```

### Writing Files

Write data to an open file:

```c
uint32_t fs_write(struct file_t *file, const void *buffer, uint32_t size);
```

**Parameters:**
- `file`: Open file handle (must be opened with FS_WRITE)
- `buffer`: Source buffer
- `size`: Number of bytes to write

**Returns:**
- Number of bytes actually written
- Negative value on error (disk full, permission denied, etc.)

**Example:**
```c
const char *data = "Hello, SecureOS!";
struct file_t *f = fs_open("/message.txt", FS_CREATE | FS_WRITE);

uint32_t written = fs_write(f, data, strlen(data));
if (written == strlen(data)) {
    serial_write("Data written successfully\n");
}
```

### Seeking in Files

Change read/write position:

```c
int fs_seek(struct file_t *file, int32_t offset, uint8_t whence);
```

**Parameters:**
- `file`: Open file handle
- `offset`: Offset in bytes
- `whence`: Reference point:
  - `FS_SEEK_SET`: Absolute position from start
  - `FS_SEEK_CUR`: Relative to current position
  - `FS_SEEK_END`: Relative to end

**Returns:**
- `0` on success
- Negative value on error

**Example:**
```c
struct file_t *f = fs_open("/data.bin", FS_READ);

// Seek to byte 100
fs_seek(f, 100, FS_SEEK_SET);

// Seek forward 50 bytes
fs_seek(f, 50, FS_SEEK_CUR);

// Seek to last 10 bytes
fs_seek(f, -10, FS_SEEK_END);
```

### Closing Files

Close an open file:

```c
int fs_close(struct file_t *file);
```

**Parameters:**
- `file`: Open file handle

**Returns:**
- `0` on success
- Negative value on error

**Example:**
```c
struct file_t *f = fs_open("/file.txt", FS_READ);
// ... use file ...
fs_close(f);
```

## Directory Operations

### Creating Directories

Create a new directory:

```c
int fs_mkdir(const char *path);
```

**Parameters:**
- `path`: Directory path (e.g., "/home/user")

**Returns:**
- `0` on success
- Negative value on error

**Example:**
```c
int result = fs_mkdir("/home/newuser");
if (result == 0) {
    serial_write("Directory created\n");
} else {
    serial_write("Failed to create directory\n");
}
```

### Removing Directories

Remove an empty directory:

```c
int fs_rmdir(const char *path);
```

**Parameters:**
- `path`: Directory path

**Returns:**
- `0` on success
- Negative value on error (directory not empty, doesn't exist, etc.)

**Example:**
```c
int result = fs_rmdir("/home/olduser");
if (result != 0) {
    serial_write("Directory not empty or doesn't exist\n");
}
```

### Opening Directories

Open a directory for enumeration:

```c
struct dir_t *fs_opendir(const char *path);
```

**Parameters:**
- `path`: Directory path

**Returns:**
- Valid directory handle on success
- `NULL` on failure

**Example:**
```c
struct dir_t *dir = fs_opendir("/home");
if (dir == NULL) {
    serial_write("Cannot open directory\n");
}
```

### Reading Directory Entries

Read the next entry in a directory:

```c
struct directory_entry_t *fs_readdir(struct dir_t *dir);
```

**Parameters:**
- `dir`: Open directory handle

**Returns:**
- Pointer to directory entry on success
- `NULL` at end of directory

**Example:**
```c
struct directory_entry_t *entry;
struct dir_t *dir = fs_opendir("/home");

while ((entry = fs_readdir(dir)) != NULL) {
    serial_printf("Found: %s (size: %d)\n", entry->filename, entry->size);
}
```

### Closing Directories

Close an open directory:

```c
int fs_closedir(struct dir_t *dir);
```

## File System Utilities

### Getting File Stats

Get file metadata:

```c
int fs_stat(const char *path, struct inode_t *stat);
```

**Parameters:**
- `path`: File path
- `stat`: Output inode structure

**Returns:**
- `0` on success
- Negative value on error

**Example:**
```c
struct inode_t stats;
int result = fs_stat("/data.txt", &stats);
if (result == 0) {
    serial_printf("File size: %d bytes\n", stats.size);
    serial_printf("Permissions: %o\n", stats.permissions);
}
```

### Deleting Files

Delete a file:

```c
int fs_unlink(const char *path);
```

**Parameters:**
- `path`: File path

**Returns:**
- `0` on success
- Negative value on error

**Example:**
```c
int result = fs_unlink("/tempfile.txt");
if (result != 0) {
    serial_write("Cannot delete file\n");
}
```

### Renaming Files

Rename or move a file:

```c
int fs_rename(const char *old_path, const char *new_path);
```

**Parameters:**
- `old_path`: Current file path
- `new_path`: New file path

**Returns:**
- `0` on success
- Negative value on error

**Example:**
```c
int result = fs_rename("/old.txt", "/new.txt");
```

### Changing Permissions

Modify file permissions:

```c
int fs_chmod(const char *path, uint16_t mode);
```

**Parameters:**
- `path`: File path
- `mode`: New permissions (Unix format: 0755)

**Returns:**
- `0` on success
- Negative value on error

**Example:**
```c
// Make file read-only for owner
fs_chmod("/config.txt", 0400);

// Make executable by all
fs_chmod("/script.sh", 0755);
```

## Cluster Management

### Cluster Allocation

Allocate a cluster from the free pool:

```c
uint32_t fs_alloc_cluster(void);
```

**Returns:**
- Valid cluster number on success
- `0` or error code on failure

### Cluster Deallocation

Free a cluster back to the pool:

```c
int fs_free_cluster(uint32_t cluster);
```

**Parameters:**
- `cluster`: Cluster number to free

**Returns:**
- `0` on success
- Negative value on error

### Getting Next Cluster in Chain

Follow FAT chain:

```c
uint32_t fs_get_next_cluster(uint32_t cluster);
```

**Parameters:**
- `cluster`: Current cluster number

**Returns:**
- Next cluster in chain
- `0` if end of chain
- Error code if invalid

## Permissions

### Permission Model

Files use Unix-style permissions (9 bits):

```
rwx rwx rwx
│   │   │
│   │   └─ Others (execute, write, read)
│   └───── Group (execute, write, read)
└───────── Owner (execute, write, read)
```

**Examples:**
- `0644` (rw-r--r--): Owner can read/write, others read-only
- `0755` (rwxr-xr-x): Owner full access, others execute
- `0400` (r--------): Owner read-only, none others
- `0000`: No access for anyone

### Checking Permissions

The filesystem automatically enforces permissions:

```c
// This will fail if user lacks permission
struct file_t *f = fs_open("/root/secret.txt", FS_READ);
if (f == NULL) {
    serial_write("Permission denied\n");
}
```

## Error Codes

Standard filesystem error codes:

```
 0: Success
-1: Generic error
-2: File not found
-3: Permission denied
-4: Invalid argument
-5: No space left on device
-6: File exists
-7: Is a directory
-8: Not a directory
-9: Bad file descriptor
-10: Operation not supported
-11: Out of memory
-12: Corrupted filesystem
```

## Filesystem Statistics

### Getting Free Space

Get available free space:

```c
uint64_t fs_get_free_space(void);
```

**Returns:**
- Free space in bytes

**Example:**
```c
uint64_t free = fs_get_free_space();
serial_printf("Free space: %lld MB\n", free / (1024 * 1024));
```

### Getting Total Space

Get total filesystem capacity:

```c
uint64_t fs_get_total_space(void);
```

**Returns:**
- Total capacity in bytes

## Example: Basic File Operations

```c
// Create and write a file
void write_config(void) {
    struct file_t *f = fs_open("/etc/config.conf", FS_CREATE | FS_WRITE);
    if (f == NULL) {
        serial_write("Failed to create config file\n");
        return;
    }
    
    const char *config = "[system]\nversion=1\nmode=secure\n";
    fs_write(f, config, strlen(config));
    fs_close(f);
}

// Read and parse a file
void read_config(void) {
    struct file_t *f = fs_open("/etc/config.conf", FS_READ);
    if (f == NULL) {
        serial_write("Config file not found\n");
        return;
    }
    
    char buffer[256];
    uint32_t bytes = fs_read(f, buffer, sizeof(buffer) - 1);
    buffer[bytes] = '\0';
    
    serial_write("Config contents:\n");
    serial_write(buffer);
    
    fs_close(f);
}

// List directory contents
void list_directory(const char *path) {
    struct dir_t *dir = fs_opendir(path);
    if (dir == NULL) {
        serial_printf("Cannot open %s\n", path);
        return;
    }
    
    struct directory_entry_t *entry;
    serial_printf("Contents of %s:\n", path);
    
    while ((entry = fs_readdir(dir)) != NULL) {
        const char *type = (entry->type == DIR_ENTRY_FILE) ? "FILE" : "DIR";
        serial_printf("  %s %-20s %10d bytes\n", 
            type, entry->filename, entry->size);
    }
    
    fs_closedir(dir);
}
```

## Performance Tips

1. **Minimize Seeks:** Batch file operations to reduce seeking overhead
2. **Buffer I/O:** Use appropriately sized buffers (512 bytes to 4KB)
3. **Cluster Awareness:** Understand cluster sizes for optimal performance
4. **Delayed Writes:** Consider caching writes for better throughput
5. **FAT Caching:** Cache FAT blocks to speed up cluster chain traversal

## Testing

Run filesystem tests:

```bash
make test
```

Test coverage includes:
- File creation/deletion
- Read/write operations
- Directory management
- Permission checking
- Cluster management
- Error handling
- Large file support

## References

- [FAT32 Specification](https://en.wikipedia.org/wiki/File_Allocation_Table)
- [Linux ext4 Filesystem](https://www.kernel.org/doc/html/latest/filesystems/ext4/)
- [POSIX File I/O](https://pubs.opengroup.org/onlinepubs/9699919799/basedefs/unistd.h.html)
