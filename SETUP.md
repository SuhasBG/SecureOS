# Development Environment Setup Guide

## Overview
This guide walks you through setting up the complete development environment for building and testing the SecureOS-64 operating system prototype.

---

## Prerequisites

### Minimum System Requirements

| Requirement | Minimum | Recommended |
|-------------|---------|-------------|
| **OS** | Windows 10/11, Ubuntu 20.04+, macOS 10.15+ | Windows 11, Ubuntu 22.04+, macOS 12+ |
| **CPU** | Dual-core | Quad-core or better |
| **RAM** | 8GB | 16GB or more |
| **Storage** | 20GB free | 50GB free SSD |
| **Virtualization** | Not required | VT-x/AMD-V enabled in BIOS |

---

## Installation Instructions

### Option A: Windows 10/11 (Recommended for Development)

#### Step 1: Install MSYS2 (MinGW/Bash Environment)

1. Download MSYS2 from https://www.msys2.org/
2. Run the installer and select default options
3. Launch MSYS2 terminal
4. Update packages:
   ```bash
   pacman -Syuu
   ```

#### Step 2: Install Build Tools

```bash
# In MSYS2 terminal
pacman -S base-devel
pacman -S mingw-w64-x86_64-toolchain
pacman -S nasm
pacman -S git
pacman -S python3
pacman -S make
```

#### Step 3: Install Cross-Compiler (GCC for x86_64-elf)

```bash
# Create directory for cross-compiler
mkdir -p ~/opt/cross
cd ~/opt/cross

# Download pre-built x86_64-elf toolchain OR compile from source

# Option A: Use pre-built (recommended)
curl -O https://github.com/lordmilko/i686-elf-tools/releases/download/7.1.0/i686-elf-tools-windows.zip
unzip i686-elf-tools-windows.zip
# Add to PATH: C:\path\to\i686-elf-tools\bin

# Option B: Compile from source (advanced)
# Follow instructions at: https://wiki.osdev.org/GCC_Cross-Compiler
```

#### Step 4: Install QEMU

```bash
# Option A: Using Chocolatey (if installed)
choco install qemu

# Option B: Manual download
# Download from https://www.qemu.org/download/
# Add to PATH
```

#### Step 5: Install GDB (Debugging)

```bash
pacman -S gdb
# Or download GDB from GNU website
```

#### Step 6: Add to PATH

Edit your MSYS2 `.bashrc`:
```bash
# ~/.bashrc
export PATH="/c/Program Files/qemu:$PATH"
export PATH="$HOME/opt/cross/bin:$PATH"
export PATH="/mingw64/bin:$PATH"
```

Reload:
```bash
source ~/.bashrc
```

---

### Option B: Ubuntu/Debian Linux (Easiest Setup)

#### Step 1: Update System

```bash
sudo apt update && sudo apt upgrade -y
```

#### Step 2: Install Required Packages

```bash
sudo apt install -y \
    build-essential \
    gcc \
    g++ \
    make \
    nasm \
    git \
    python3 \
    python3-pip \
    qemu-system-x86 \
    qemu-utils \
    gdb \
    binutils
```

#### Step 3: Install Cross-Compiler

```bash
# Option A: Pre-built package (if available)
sudo apt install -y gcc-x86-64-linux-gnu

# Option B: Build from source (recommended for true cross-compilation)
cd ~/opt
git clone https://github.com/tianocore/edk2.git
# Or download pre-built x86_64-elf compiler
wget https://github.com/osdev.org/builds/x86_64-elf-gcc-12.tar.gz
tar xzf x86_64-elf-gcc-12.tar.gz
export PATH="$HOME/opt/x86_64-elf/bin:$PATH"
```

#### Step 4: Verify Installation

```bash
gcc --version
nasm --version
qemu-system-x86_64 --version
gdb --version
make --version
```

---

### Option C: macOS (Intel/Apple Silicon)

#### Step 1: Install Homebrew

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

#### Step 2: Install Dependencies

```bash
brew install gcc nasm qemu gdb gnu-sed gnu-tar binutils make git python@3.11
```

#### Step 3: Install Cross-Compiler

```bash
# Using Homebrew (if available)
brew install x86_64-elf-gcc

# Or build from source
cd ~/opt
wget https://ftpmirror.gnu.org/gcc/gcc-12.2.0/gcc-12.2.0.tar.xz
tar xf gcc-12.2.0.tar.xz
cd gcc-12.2.0
./contrib/download_prerequisites
mkdir build && cd build
../configure --target=x86_64-elf --prefix=$HOME/opt/x86_64-elf \
             --enable-languages=c,c++ --without-headers
make -j4
make install
```

#### Step 4: Add to PATH

```bash
# ~/.zshrc or ~/.bash_profile
export PATH="$HOME/opt/x86_64-elf/bin:$PATH"
export PATH="/usr/local/opt/gnu-sed/libexec/gnubin:$PATH"
```

---

## Verification Checklist

After installation, verify everything is working:

```bash
# Check compiler
x86_64-elf-gcc --version

# Check assembler
nasm --version

# Check QEMU
qemu-system-x86_64 --version

# Check GDB
gdb --version

# Check Make
make --version

# Check Git
git --version

# Check Python
python3 --version
```

Expected output example:
```
x86_64-elf-gcc (GCC) 12.2.0
NASM version 2.15.05
QEMU emulator version 7.2.0
GNU gdb (GDB) 12.1
GNU Make 4.3
```

---

## Project Setup

### Clone/Initialize Repository

```bash
cd d:\AI-Projects\secure-os-64bit
# or
cd ~/projects/secure-os-64bit

# Initialize Git
git init
git config user.name "Your Name"
git config user.email "your.email@example.com"
```

### Create .gitignore

```bash
cat > .gitignore << 'EOF'
# Build artifacts
build/
*.o
*.elf
*.bin
*.iso
*.img
*.gz

# Debug files
*.dSYM/
*.su
*.gch
core

# IDE
.vscode/
.idea/
*.swp
*.swo

# OS specific
.DS_Store
Thumbs.db
*.exe
EOF

git add .gitignore
git commit -m "Initial commit: Add gitignore"
```

---

## Build Environment Configuration

### Create Makefile.config

Create `Makefile.config` in project root:

```makefile
# Compiler and tools configuration
CC = x86_64-elf-gcc
AS = nasm
LD = x86_64-elf-ld
OBJCOPY = x86_64-elf-objcopy
OBJDUMP = x86_64-elf-objdump
AR = x86_64-elf-ar

# Compiler flags
CFLAGS = -O0 -g3 -Wall -Wextra -Isrc -nostdlib -nostartfiles -nodefaultlibs
ASFLAGS = -f elf64 -g dwarf2
LDFLAGS = -T linker.ld -m elf_x86_64

# Architecture
ARCH = x86_64
BITS = 64

# Virtualization
QEMU = qemu-system-x86_64
QEMU_FLAGS = -m 512M -smp 2 -enable-kvm -d int
GDB_PORT = 1234

# Directories
SRC_DIR = src
BUILD_DIR = build
BIN_DIR = bin
ISO_DIR = iso

# Output files
KERNEL_ELF = $(BUILD_DIR)/kernel.elf
BOOTLOADER_BIN = $(BUILD_DIR)/boot.bin
OS_ISO = $(BIN_DIR)/os.iso

.PHONY: all clean build run debug test
```

### Create Environment Load Script

Create `setup-env.sh`:

```bash
#!/bin/bash

# Load development environment variables
export PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export PATH="$PROJECT_ROOT/tools:$PATH"

# Cross-compiler paths (customize for your system)
if [[ "$OSTYPE" == "msys" ]] || [[ "$OSTYPE" == "cygwin" ]]; then
    # Windows
    export PATH="/c/Program Files/qemu:$PATH"
    export PATH="$HOME/opt/cross/bin:$PATH"
elif [[ "$OSTYPE" == "linux-gnu"* ]]; then
    # Linux
    export PATH="$HOME/opt/x86_64-elf/bin:$PATH"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    # macOS
    export PATH="$HOME/opt/x86_64-elf/bin:$PATH"
    export PATH="/usr/local/opt/gnu-sed/libexec/gnubin:$PATH"
fi

echo "✓ Development environment loaded"
echo "Project root: $PROJECT_ROOT"
echo "CC: $(which x86_64-elf-gcc)"
```

Make it executable:
```bash
chmod +x setup-env.sh
source setup-env.sh
```

---

## Testing the Setup

### Create Simple Test Build

Create `test-build.sh`:

```bash
#!/bin/bash

echo "Testing SecureOS-64 Build Environment..."
echo ""

# Check compiler
echo "1. Checking x86_64-elf-gcc..."
if command -v x86_64-elf-gcc &> /dev/null; then
    x86_64-elf-gcc --version | head -1
else
    echo "✗ x86_64-elf-gcc not found"
    exit 1
fi

# Check assembler
echo ""
echo "2. Checking NASM..."
if command -v nasm &> /dev/null; then
    nasm --version
else
    echo "✗ NASM not found"
    exit 1
fi

# Check QEMU
echo ""
echo "3. Checking QEMU..."
if command -v qemu-system-x86_64 &> /dev/null; then
    qemu-system-x86_64 --version
else
    echo "✗ QEMU not found"
    exit 1
fi

# Check GDB
echo ""
echo "4. Checking GDB..."
if command -v gdb &> /dev/null; then
    gdb --version | head -1
else
    echo "✗ GDB not found"
    exit 1
fi

# Test compilation
echo ""
echo "5. Testing compilation..."
mkdir -p build
cat > build/test.c << 'TESTEOF'
int kernel_main() {
    return 42;
}
TESTEOF

if x86_64-elf-gcc -c -O0 -nostdlib build/test.c -o build/test.o 2>&1; then
    echo "✓ Compilation successful"
    rm -f build/test.o build/test.c
else
    echo "✗ Compilation failed"
    exit 1
fi

echo ""
echo "✓ All checks passed! Ready to build SecureOS-64"
```

Make it executable and run:
```bash
chmod +x test-build.sh
./test-build.sh
```

---

## Troubleshooting

### Problem: "x86_64-elf-gcc not found"

**Solution:**
```bash
# Check if installed
which x86_64-elf-gcc

# If not found, add to PATH
export PATH="$HOME/opt/x86_64-elf/bin:$PATH"

# Or install via package manager
# Debian/Ubuntu
sudo apt install -y gcc-x86-64-linux-gnu
# macOS
brew install x86_64-elf-gcc
```

### Problem: "QEMU not found"

**Solution:**
```bash
# Debian/Ubuntu
sudo apt install -y qemu-system-x86

# macOS
brew install qemu

# Windows
# Download from https://www.qemu.org/download/ and add to PATH
```

### Problem: "NASM not found"

**Solution:**
```bash
# Debian/Ubuntu
sudo apt install -y nasm

# macOS
brew install nasm

# Windows (MSYS2)
pacman -S nasm
```

### Problem: QEMU slow or not accelerating

**Solution:**
```bash
# Check if KVM/Hypervisor is available
# Linux
kvm-ok

# If not available, remove -enable-kvm flag from QEMU commands
# Or install KVM
sudo apt install -y qemu-kvm libvirt-bin
```

### Problem: Permission denied on Linux

**Solution:**
```bash
# If KVM access denied
sudo usermod -a -G kvm $USER
newgrp kvm

# Or run with sudo
sudo qemu-system-x86_64 ...
```

---

## Next Steps

After setting up the environment:

1. ✅ Verify all tools are installed
2. 📝 Review REQUIREMENTS.md
3. 🏗️ Create Makefile in project root
4. ⚙️ Implement bootloader (bootloader/)
5. 🔧 Implement kernel (kernel/)
6. 🧪 Create test suite (tests/)
7. 📚 Generate documentation (docs/)

---

## Quick Reference Commands

```bash
# Load environment
source setup-env.sh

# Build project
make clean && make all

# Run in QEMU
make run

# Debug with GDB
make debug

# Run tests
make test

# Clean build artifacts
make clean
```

---

**Document Version**: 1.0
**Last Updated**: 2026-04-21
**Status**: Ready for Setup
