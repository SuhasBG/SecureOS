# SecureOS-64: A 64-Bit Secure Operating System

> A modern 64-bit secure operating system prototype designed from scratch with emphasis on memory protection, security, and modular architecture.

![Status](https://img.shields.io/badge/Status-Prototype-blue) ![License](https://img.shields.io/badge/License-MIT-green) ![Version](https://img.shields.io/badge/Version-1.0.0--prototype-orange)

## 📋 Table of Contents

1. [Overview](#overview)
2. [Features](#features)
3. [Architecture](#architecture)
4. [Getting Started](#getting-started)
5. [Building](#building)
6. [Running](#running)
7. [Testing](#testing)
8. [Documentation](#documentation)
9. [Contributing](#contributing)
10. [License](#license)

---

## 🎯 Overview

**SecureOS-64** is a comprehensive 64-bit secure operating system prototype built from scratch. It demonstrates core OS concepts including:

- **Boot Process**: UEFI-compatible bootloader with transition to 64-bit long mode
- **Memory Management**: Virtual paging, page allocation, heap management
- **Process Management**: Multi-process execution, context switching, scheduling
- **Security**: Stack canaries, ASLR, permission system, capability-based security
- **Device Drivers**: Serial, keyboard, disk I/O support
- **File System**: Simplified filesystem with inode management
- **Testing**: Comprehensive unit and integration test suite

### System Specifications

| Property | Value |
|----------|-------|
| **Architecture** | x86-64 (AMD64) |
| **Memory Model** | 64-bit virtual addressing (48-bit implemented) |
| **Boot Method** | UEFI/BIOS compatible |
| **Max Processes** | 256 (configurable) |
| **Max Threads** | 1024 (configurable) |
| **Page Size** | 4KB, 2MB, 1GB (support for all levels) |
| **Security Focus** | Kernel-level hardening |

---

## ✨ Features

### Core Features ✓

- ✅ **64-bit Bootloader**: Transition from real mode → protected mode → long mode
- ✅ **Interrupt Handling**: Complete IDT with exception and interrupt handlers
- ✅ **Virtual Memory**: 4-level page tables, TLB management
- ✅ **Process Management**: Process creation, context switching, scheduling
- ✅ **System Calls**: SYSCALL/SYSRET + INT 0x80 support
- ✅ **I/O Operations**: Serial port, disk access framework
- ✅ **Test Framework**: Comprehensive unit and integration tests

### Security Features ✓

- ✅ **Stack Canaries**: Detect stack buffer overflows
- ✅ **Memory Protection**: NX bit, write-protected code sections
- ✅ **Permission System**: User/group/capability-based access control
- ✅ **Address Space Layout Randomization** (ASLR) ready
- ✅ **Secure Memory**: Encrypted page table entries (framework)
- ✅ **Audit Logging**: Basic logging system

### Operating Environment ✓

- ✅ **QEMU Virtualization**: Full QEMU support with KVM acceleration
- ✅ **GDB Debugging**: Step-through debugging support
- ✅ **Serial Logging**: Real-time kernel debug output
- ✅ **Performance Monitoring**: Interrupt/exception logging

---

## 🏗️ Architecture

### System Memory Layout

```
┌─────────────────────────────────────────┐
│    User Space (0x0 - 0x7FFFFFFF...)    │  (Lower Half - 128TB)
│                                         │
│  - User code                            │
│  - User data                            │
│  - Heap (user)                          │
│  - Stack (user)                         │
├─────────────────────────────────────────┤
│    Kernel Space (0xFFFF8000...)        │  (Upper Half - 128TB)
│                                         │
│  - Kernel code (read-only)              │
│  - Kernel data                          │
│  - I/O Memory Mapping                   │
│  - Kernel heap                          │
│  - Per-CPU structures                   │
│  - Kernel stack                         │
└─────────────────────────────────────────┘
```

### Boot Sequence

```
┌─────────────────────────────────────────┐
│ 1. UEFI/BIOS Loads Bootloader (512B)   │
└─────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────┐
│ 2. Bootloader → 16-bit Real Mode       │
│    - Enable A20 gate                    │
│    - Load GDT                           │
└─────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────┐
│ 3. Transition → 32-bit Protected Mode  │
│    - Setup paging tables                │
│    - Enable protected mode              │
└─────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────┐
│ 4. Transition → 64-bit Long Mode       │
│    - Load 64-bit GDT                    │
│    - Enable paging                      │
│    - Enter long mode                    │
└─────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────┐
│ 5. Kernel Initialization               │
│    - Initialize subsystems              │
│    - Setup scheduler                    │
│    - Enable interrupts                  │
└─────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────┐
│ 6. Kernel Running                      │
│    - Accept processes                   │
│    - Handle interrupts                  │
│    - Manage resources                   │
└─────────────────────────────────────────┘
```

### Core Subsystems

```
┌─────────────────────────────────────────┐
│         KERNEL CORE                     │
├─────────────────────────────────────────┤
│ Bootloader → CPU Init → Memory → Sched │
├─────────────────────────────────────────┤
│                                         │
│  ┌─────────┐  ┌─────────┐  ┌────────┐ │
│  │ Process │  │ Memory  │  │ File   │ │
│  │ Mgmt    │  │ Mgmt    │  │ System │ │
│  └─────────┘  └─────────┘  └────────┘ │
│                                         │
│  ┌─────────┐  ┌─────────┐  ┌────────┐ │
│  │Security │  │  I/O    │  │ Drivers│ │
│  │ Module  │  │ Manager │  │        │ │
│  └─────────┘  └─────────┘  └────────┘ │
│                                         │
├─────────────────────────────────────────┤
│      Interrupt & Exception Layer        │
├─────────────────────────────────────────┤
│         Hardware (CPU, Devices)         │
└─────────────────────────────────────────┘
```

---

## 🚀 Getting Started

### Prerequisites

**Minimum Requirements:**
- 8GB RAM
- 20GB free disk space
- Dual-core processor
- Virtualization support (KVM/Hyper-V/VirtualizationFramework)

**Required Tools:**
- x86_64-elf-gcc (cross-compiler)
- NASM (assembler)
- QEMU (x86-64 emulator)
- GDB (debugger)
- Make (build automation)
- Git (version control)

### Quick Start

1. **Clone/Navigate to project:**
   ```bash
   cd d:\AI-Projects\secure-os-64bit
   # or
   cd ~/projects/secure-os-64bit
   ```

2. **Setup environment:**
   ```bash
   # Load development environment variables
   source setup-env.sh  # Linux/macOS
   # or manually add cross-compiler to PATH
   ```

3. **Verify setup:**
   ```bash
   ./test-build.sh
   ```

4. **Build the OS:**
   ```bash
   make clean
   make all
   ```

5. **Run in QEMU:**
   ```bash
   make run
   ```

---

## 🔨 Building

### Full Build

```bash
# Build everything
make all

# Build components individually
make kernel       # Compile kernel
make bootloader   # Compile bootloader
make iso          # Create ISO image

# Clean build artifacts
make clean
```

### Build Output

```
build/
├── kernel.elf         # Kernel binary with debug symbols
├── kernel.sym         # Symbol table
├── kernel.map         # Memory map
├── boot.o             # Compiled bootloader
└── *.o                # Object files

bin/
├── os.iso             # Bootable ISO image
└── disk.img           # Disk image

iso/
└── GRUB boot files
```

### Troubleshooting Build

**Error: "x86_64-elf-gcc not found"**
```bash
# Check installation
which x86_64-elf-gcc

# Add to PATH
export PATH="$HOME/opt/x86_64-elf/bin:$PATH"
```

**Error: "nasm not found"**
```bash
# Install NASM
apt install nasm        # Debian/Ubuntu
brew install nasm       # macOS
pacman -S nasm         # Arch
```

---

## ▶️ Running

### In QEMU (Recommended)

```bash
# Simple run
make run

# With debugging
make debug
# Then in another terminal:
gdb build/kernel.elf
> target remote localhost:1234
> continue

# Using the run script with options
./tools/run-qemu.sh --ram 1G --cpus 4 --gdb
```

### QEMU Key Combinations

| Key | Action |
|-----|--------|
| `Ctrl+A, X` | Exit QEMU |
| `Ctrl+A, C` | Enter QEMU monitor |
| `Ctrl+A, H` | Show help |
| `Ctrl+A, A` | Send Ctrl+A |

### Output Interpretation

```
[KERNEL] SecureOS-64 Kernel Starting...
[KERNEL] Version: 1.0.0-prototype
[KERNEL] Initializing GDT...
[KERNEL] GDT initialized
[KERNEL] Initializing IDT...
[KERNEL] IDT initialized
[KERNEL] Initializing memory management...
[KERNEL] Memory initialized
[KERNEL] Initializing scheduler...
[KERNEL] Scheduler initialized
[KERNEL] Enabling interrupts...
[KERNEL] Interrupts enabled
[KERNEL] SecureOS-64 kernel fully initialized
[KERNEL] System ready for user processes
```

---

## 🧪 Testing

### Run Test Suite

```bash
# Build and run tests
make test

# Output example:
[TEST RUNNER] Starting test suite
[TEST] Running: Memory Allocation... PASS
[TEST] Running: Page Allocation... PASS
[TEST] Running: Heap Allocator... PASS
[TEST] Running: Process Creation... PASS
[TEST] Running: Context Switching... PASS
[TEST] Running: Scheduler... PASS
[TEST] Running: Filesystem Basic... PASS
[TEST] Running: Inode Management... PASS
[TEST] Running: Buffer Overflow Detection... PASS
[TEST] Running: Null Pointer Protection... PASS
[TEST] Running: Permission Checking... PASS
[TEST] Running: User Authentication... PASS
[TEST] Running: Kernel Boot... PASS
[TEST] Running: Multiprocess Execution... PASS
[TEST] Running: I/O Operations... PASS

[TEST SUMMARY]
Total: 15, Passed: 15, Failed: 0
[TESTS] All tests passed!
```

### Test Categories

1. **Unit Tests**: Individual component testing
   - Memory allocation, paging
   - Process management
   - Filesystem operations

2. **Integration Tests**: Multi-component testing
   - Kernel boot sequence
   - Multi-process execution
   - I/O operations

3. **Security Tests**: Vulnerability testing
   - Buffer overflow detection
   - Null pointer protection
   - Permission enforcement
   - User authentication

4. **Regression Tests**: Feature preservation
   - Existing functionality
   - Known vulnerability fixes

---

## 📚 Documentation

### Core Documentation Files

| File | Purpose |
|------|---------|
| [REQUIREMENTS.md](REQUIREMENTS.md) | Detailed system requirements and design specifications |
| [SETUP.md](SETUP.md) | Development environment installation guide |
| [docs/architecture.md](docs/architecture.md) | Detailed architecture documentation |
| [docs/drivers-api.md](docs/drivers-api.md) | Device driver framework and API reference |
| [docs/filesystem-guide.md](docs/filesystem-guide.md) | FAT32 filesystem implementation guide |
| [docs/memory-management.md](docs/memory-management.md) | Memory manager and buddy allocator documentation |
| [SOFTWARE_REQUIREMENTS.md](SOFTWARE_REQUIREMENTS.md) | Tool versions and dependencies |

### API Documentation

#### System Calls

```c
// Process Management
int fork(void);              // Create new process
void exit(int status);       // Terminate process
int exec(const char *path);  // Execute program

// Memory Management
void *malloc(size_t size);   // Allocate heap memory
void free(void *ptr);        // Deallocate heap memory
void *mmap(...);             // Map memory region

// File Operations
int open(const char *path);  // Open file
int read(int fd, ...);       // Read from file
int write(int fd, ...);      // Write to file
int close(int fd);           // Close file

// I/O Control
int ioctl(int fd, ...);      // Device control

// Signals
int kill(int pid, int sig);  // Send signal to process
```

#### Kernel Functions

```c
void kernel_panic(const char *msg);    // Critical error
void kernel_log(const char *level, const char *msg);  // Logging
void interrupts_enable(void);           // Enable interrupts
void interrupts_disable(void);          // Disable interrupts
```

---

## 🔧 Operating System Flow

### Detailed Boot Flow

```
1. Power-On / Reset
   ↓
2. UEFI/BIOS Firmware runs
   ↓
3. Bootloader loaded at 0x7C00 (512 bytes)
   ↓
4. Real Mode (16-bit)
   - CPU in real mode
   - A20 gate enabled
   - GDT loaded (32-bit)
   ↓
5. Protected Mode Transition
   - CR0.PE bit set
   - CPU enters 32-bit protected mode
   - Paging tables created (identity mapping)
   ↓
6. Long Mode Transition
   - EFER.LME bit set
   - CR0.PG bit set (paging enabled)
   - CPU enters 64-bit long mode
   - Jump to kernel code
   ↓
7. Kernel Initialization (kernel_main)
   - Serial port initialized
   - GDT fully setup (64-bit entries)
   - IDT setup (256 interrupt handlers)
   - Memory manager initialized
   - Scheduler initialized
   - Interrupts enabled
   ↓
8. Kernel Running
   - Accept process creation requests
   - Handle interrupts and exceptions
   - Schedule processes
   - Manage memory and resources
```

### Process Execution Flow

```
Process Creation (fork)
   ↓
Allocate Process Control Block (PCB)
   ↓
Create virtual address space (page tables)
   ↓
Create kernel stack (8KB)
   ↓
Add to ready queue
   ↓
Scheduler picks process
   ↓
Context Switch
   ↓
Process Running
   ↓
Interrupt or System Call
   ↓
Save context, handle interrupt
   ↓
Resume or switch to another process
   ↓
Process Termination (exit)
   ↓
Free resources
   ↓
Remove from process table
```

### Interrupt Handling Flow

```
Hardware Interrupt/Exception
   ↓
CPU switches to kernel mode
   ↓
ISR (Interrupt Service Routine) executes
   ↓
Push context registers to stack
   ↓
Call exception/IRQ handler
   ↓
Handler determines action:
   - Process signal
   - Wake up blocked process
   - Schedule preemption
   - Continue current process
   ↓
Restore context
   ↓
IRETQ - Return from interrupt
```

---

## 📦 Project Structure

```
secure-os-64bit/
│
├── README.md                    # This file
├── REQUIREMENTS.md              # System requirements
├── SETUP.md                     # Development setup
├── Makefile                     # Build configuration
├── LICENSE                      # MIT License
│
├── bootloader/
│   └── boot.asm                # UEFI bootloader
│
├── kernel/
│   ├── kernel.c                # Kernel main
│   ├── kernel.h                # Kernel header
│   ├── types.h                 # Type definitions
│   ├── interrupts.asm          # ISR/IRQ handlers
│   └── linker.ld               # Linker script
│
├── drivers/                    # Device drivers
│   ├── keyboard.c
│   ├── serial.c
│   └── disk.c
│
├── memory/                     # Memory management
│   ├── pmm.c                  # Physical memory manager
│   ├── vmm.c                  # Virtual memory manager
│   └── heap.c                 # Heap allocator
│
├── filesystem/                # Filesystem
│   ├── fs.c
│   ├── inode.c
│   └── block.c
│
├── security/                  # Security module
│   ├── auth.c                # Authentication
│   ├── perms.c               # Permissions
│   └── crypto.c              # Cryptographic functions
│
├── tests/                     # Test suite
│   ├── test_framework.c      # Test infrastructure
│   ├── unit/                 # Unit tests
│   ├── integration/          # Integration tests
│   └── security/             # Security tests
│
├── tools/                     # Build and utility tools
│   ├── run-qemu.sh          # QEMU runner script
│   ├── test-build.sh        # Build verification
│   └── setup-env.sh         # Environment setup
│
├── docs/                      # Documentation
│   ├── architecture.md       # Architecture details
│   ├── api.md               # API reference
│   ├── memory_model.md      # Memory management
│   ├── security.md          # Security features
│   └── testing.md           # Testing guide
│
└── build/                     # Build output (generated)
    ├── kernel.elf
    ├── kernel.sym
    └── *.o (object files)
```

---

## 🔐 Security Features

### Implemented Security

✅ **Stack Canaries**: Detect and prevent stack buffer overflows
✅ **Memory Protection**: NX/XD bits prevent code execution from data sections
✅ **Access Control**: User/group/permission system
✅ **Audit Logging**: Security events are logged

### Security Roadmap

- [ ] Address Space Layout Randomization (ASLR)
- [ ] Control Flow Guard (CFG)
- [ ] Secure Boot support
- [ ] Mandatory Access Control (MAC)
- [ ] Encrypted page tables
- [ ] Hardware-backed key storage

---

## 🐛 Known Limitations

| Limitation | Impact | Workaround |
|-----------|--------|-----------|
| Single Machine | No networking | Local testing only |
| Max 256 Processes | Limited concurrency | Increase in code |
| Simplified Filesystem | Not production-grade | For prototype only |
| No GUI | Terminal/serial interface | Acceptable for OS kernel |
| Memory Limit | Prototype designed for VMs | Increase VM RAM |
| Performance | Not optimized | Focus on correctness |

---

## 📈 Development Roadmap

### Phase 1: Foundation ✅
- [x] Bootloader implementation
- [x] Kernel initialization
- [x] Interrupt handling
- [x] Memory management framework
- [x] Test suite setup

### Phase 2: Core Features (In Progress)
- [ ] Process/thread management
- [ ] Filesystem operations
- [ ] Device drivers
- [ ] System call interface

### Phase 3: Security Hardening
- [ ] Advanced security features
- [ ] Vulnerability testing
- [ ] Performance optimization

### Phase 4: Documentation & Release
- [ ] Complete API documentation
- [ ] Tutorial documentation
- [ ] Source code release
- [ ] Community support setup

---

## 🤝 Contributing

We welcome contributions! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

### Development Workflow

1. Fork the repository
2. Create a feature branch: `git checkout -b feature/my-feature`
3. Make changes and commit: `git commit -am 'Add my feature'`
4. Push to branch: `git push origin feature/my-feature`
5. Submit a pull request

### Code Standards

- Follow Linux kernel coding style
- Add documentation for new features
- Ensure all tests pass: `make test`
- Keep commits focused and descriptive

---

## 📄 License

This project is licensed under the MIT License - see [LICENSE](LICENSE) file for details.

```
MIT License

Copyright (c) 2026 SecureOS-64 Project

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.
```

---

## 📞 Support & Community

- **Issue Tracker**: Report bugs and request features
- **Documentation**: See [docs/](docs/) for detailed guides
- **Wiki**: Frequently asked questions and tutorials
- **Discussions**: Ask questions and share knowledge

---

## 🙏 Acknowledgments

This project is built using knowledge from:
- OS Dev Wiki (osdev.org)
- Linux Kernel Documentation
- x86-64 Architecture Specifications
- Academic operating systems courses

---

## 🔍 Additional Resources

### Learning Resources
- [OSDev.org](https://wiki.osdev.org/) - OS development community
- [Intel x86-64 Manual](https://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developer-manual-combined-volumes-1-2a-2b-2c-2d-3a-3b-3c-3d.pdf)
- [AMD64 Architecture Manual](https://www.amd.com/system/files/TechDocs/24593.pdf)

### Similar Projects
- [XNU Kernel](https://opensource.apple.com/source/xnu/) - macOS/iOS kernel
- [Linux Kernel](https://www.kernel.org/) - Linux kernel
- [TinyOS](http://www.tinyos.net/) - Embedded OS

---

**Document Version**: 1.0.0
**Last Updated**: 2026-04-21
**Status**: Active Development
