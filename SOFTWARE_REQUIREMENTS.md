# Software Requirements for SecureOS-64

## Complete List of Required Software

This document provides a comprehensive list of all software required to develop, build, test, and run SecureOS-64.

---

## 🔧 Build & Compilation Tools

### Essential Tools (Required)

| Software | Version | Purpose | Platform |
|----------|---------|---------|----------|
| **GCC Cross-Compiler** | 12.x+ | x86_64-elf-gcc for kernel compilation | Linux/macOS/Windows |
| **GNU Binutils** | 2.37+ | Linker, assembler tools for ELF format | Linux/macOS/Windows |
| **NASM** | 2.15+ | x86 assembly assembler | Linux/macOS/Windows |
| **GNU Make** | 4.x+ | Build automation | Linux/macOS/Windows |
| **GNU Binutils LD** | 2.37+ | ELF linker | Linux/macOS/Windows |

### Installation by Platform

#### Windows (MSYS2)

```bash
# Update package manager
pacman -Syuu

# Install essential build tools
pacman -S base-devel
pacman -S mingw-w64-x86_64-toolchain
pacman -S nasm
pacman -S git
pacman -S python3

# Install cross-compiler (download pre-built)
# https://github.com/lordmilko/i686-elf-tools/releases/
```

#### Ubuntu/Debian Linux

```bash
# Update package list
sudo apt update

# Install development essentials
sudo apt install -y \
    build-essential \
    gcc \
    g++ \
    make \
    nasm \
    git \
    python3 \
    binutils

# Install cross-compiler
# Option 1: From package manager
sudo apt install -y gcc-x86-64-linux-gnu

# Option 2: Build from source or download pre-built
wget https://github.com/osdev.org/builds/x86_64-elf-gcc-12.tar.gz
tar xzf x86_64-elf-gcc-12.tar.gz
export PATH="$HOME/opt/x86_64-elf/bin:$PATH"
```

#### macOS (Homebrew)

```bash
# Install Homebrew (if not installed)
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Install development tools
brew install gcc nasm git python@3.11

# Install cross-compiler
brew install x86_64-elf-gcc
# Or compile from source if not available
```

---

## 🎮 Virtualization & Emulation

### QEMU (Required for Testing)

| Component | Version | Purpose |
|-----------|---------|---------|
| **QEMU** | 7.0+ | x86-64 emulator |
| **QEMU System x86-64** | 7.0+ | x86-64 system emulation |

#### Installation

**Windows:**
```bash
# Using Chocolatey
choco install qemu

# Or download from https://www.qemu.org/download/
# Add to PATH: C:\Program Files\qemu
```

**Ubuntu/Debian:**
```bash
sudo apt install -y qemu qemu-system-x86 qemu-utils
```

**macOS:**
```bash
brew install qemu
```

**Verify Installation:**
```bash
qemu-system-x86_64 --version
```

### KVM (Linux - Optional but Recommended)

```bash
# Check if available
kvm-ok

# Install if needed
sudo apt install -y qemu-kvm libvirt-bin

# Grant user access
sudo usermod -a -G kvm $USER
newgrp kvm
```

---

## 🐛 Debugging Tools

### GDB (GNU Debugger)

| Tool | Version | Purpose |
|------|---------|---------|
| **GDB** | 11.0+ | Kernel debugger |
| **GDB Python Support** | 11.0+ | Enhanced debugging |

#### Installation

**Windows (MSYS2):**
```bash
pacman -S gdb
```

**Ubuntu/Debian:**
```bash
sudo apt install -y gdb gdb-doc
```

**macOS:**
```bash
brew install gdb
# May require code signing for macOS
```

#### Usage

```bash
# Connect to kernel in QEMU
gdb build/kernel.elf
(gdb) target remote localhost:1234
(gdb) continue
```

### Other Debugging Tools

- **objdump**: Binary analysis
- **readelf**: ELF file inspection
- **nm**: Symbol table viewing
- **addr2line**: Address to source mapping

```bash
# Installation
apt install -y binutils  # Linux
brew install binutils    # macOS
```

---

## 🔧 Source Code Management

### Git

| Tool | Version | Purpose |
|------|---------|---------|
| **Git** | 2.30+ | Version control |
| **Git LFS** | 3.0+ (Optional) | Large file support |

#### Installation

**Windows:**
```bash
# Download from https://git-scm.com/download/win
# Or via package manager
choco install git
```

**Ubuntu/Debian:**
```bash
sudo apt install -y git
```

**macOS:**
```bash
brew install git
```

---

## 🐍 Scripting & Automation

### Python

| Tool | Version | Purpose |
|------|---------|---------|
| **Python** | 3.8+ | Build scripts, automation |
| **pip** | 20.0+ | Package manager |

#### Installation

**Windows (MSYS2):**
```bash
pacman -S python3 python3-pip
```

**Ubuntu/Debian:**
```bash
sudo apt install -y python3 python3-pip python3-dev
```

**macOS:**
```bash
brew install python@3.11
```

### Python Packages (Optional for Extended Functionality)

```bash
pip install --user \
    pytest              # Testing framework
    pytest-cov          # Code coverage
    cffi                # C bindings
    pefile              # PE file analysis
    capstone            # Disassembly engine
    keystone            # Assembly engine
```

---

## 📝 Text Editors & IDEs

### Recommended (Optional)

| Tool | Features |
|------|----------|
| **Visual Studio Code** | Lightweight, extensible, built-in terminal |
| **GNU Emacs** | Powerful, scriptable, remote editing |
| **Vim/Neovim** | Fast, keyboard-centric, everywhere available |
| **CLion** | Full IDE, excellent C/C++ support (paid) |
| **Qt Creator** | Good C++ support, reasonable resource usage |

### VS Code Extensions for OS Development

```bash
# Install recommended extensions
code --install-extension ms-vscode.cpptools
code --install-extension ms-vscode.makefile-tools
code --install-extension eamodio.gitlens
code --install-extension webfreak.debug
code --install-extension xaver.clang-format
```

---

## 📚 Documentation Tools (Optional)

| Tool | Version | Purpose |
|------|---------|---------|
| **Doxygen** | 1.9+ | API documentation generation |
| **GraphViz** | 2.40+ | Graph visualization for Doxygen |
| **Pandoc** | 2.11+ | Document format conversion |

#### Installation

```bash
# Linux
sudo apt install -y doxygen graphviz pandoc

# macOS
brew install doxygen graphviz pandoc

# Windows
choco install doxygen graphviz pandoc
```

---

## 🧪 Testing & Quality Tools (Optional)

### Static Analysis

| Tool | Purpose |
|------|---------|
| **clang-analyzer** | C/C++ static analysis |
| **cppcheck** | C/C++ static analysis |
| **splint** | C lint tool |

```bash
# Installation
apt install -y clang-tools clang cppcheck splint
```

### Code Formatting

| Tool | Purpose |
|------|---------|
| **clang-format** | Automatic code formatting |
| **astyle** | Artistic style |

```bash
# Installation
apt install -y clang-format astyle
```

---

## 🖥️ System Requirements Summary

### Minimum Build Environment

```
OS:              Windows 10/11, Ubuntu 20.04+, macOS 10.15+
CPU:             Dual-core processor (4+ cores recommended)
RAM:             8GB (16GB+ recommended)
Storage:         20GB free space (SSD recommended)
Virtualization:  Recommended (VT-x/AMD-V)
```

### Minimum Runtime Environment (for OS)

```
CPU:             x86-64 with:
                 - Long Mode (64-bit) support
                 - Physical Address Extension (PAE)
                 - NX bit support
                 - CPUID support
RAM:             512MB minimum (1GB+ recommended)
Storage:         1GB minimum
Boot Method:     UEFI or BIOS with USB support
```

---

## ✅ Verification Checklist

After installation, verify all tools:

```bash
# Check compiler
x86_64-elf-gcc --version

# Check assembler
nasm --version

# Check linker
x86_64-elf-ld --version

# Check QEMU
qemu-system-x86_64 --version

# Check debugger
gdb --version

# Check build tool
make --version

# Check version control
git --version

# Check Python
python3 --version
```

Expected Output Format:
```
x86_64-elf-gcc (GCC) 12.2.0
NASM version 2.15.05
GNU ld (GNU Binutils) 2.37
QEMU emulator version 7.2.0
GNU gdb (GDB) 12.1
GNU Make 4.3
git version 2.36.1
Python 3.10.8
```

---

## 🚀 Quick Setup Scripts

### Ubuntu/Debian Quick Install

```bash
#!/bin/bash
set -e

echo "Installing SecureOS-64 development environment..."

# Update system
sudo apt update && sudo apt upgrade -y

# Install all dependencies
sudo apt install -y \
    build-essential gcc g++ make nasm git \
    python3 python3-pip \
    qemu qemu-system-x86 qemu-utils \
    gdb binutils \
    doxygen graphviz

# Create opt directory
mkdir -p ~/opt/cross

# Download and install cross-compiler (example)
cd ~/opt/cross
wget https://github.com/osdev.org/builds/x86_64-elf-gcc-12.tar.gz
tar xzf x86_64-elf-gcc-12.tar.gz

# Add to PATH
echo 'export PATH="$HOME/opt/x86_64-elf/bin:$PATH"' >> ~/.bashrc

echo "Installation complete!"
echo "Please run: source ~/.bashrc"
```

### macOS Quick Install

```bash
#!/bin/bash
set -e

echo "Installing SecureOS-64 development environment..."

# Update Homebrew
brew update
brew upgrade

# Install all dependencies
brew install gcc make nasm git python@3.11 qemu gdb

# Install cross-compiler (if available in tap)
brew tap osdev/osdev
brew install osdev/osdev/x86_64-elf-gcc

echo "Installation complete!"
```

---

## 🔗 Download Links

### Official Download Sites

| Software | URL |
|----------|-----|
| GCC | https://gcc.gnu.org/releases.html |
| Binutils | https://www.gnu.org/software/binutils/ |
| NASM | https://www.nasm.us/ |
| QEMU | https://www.qemu.org/download/ |
| GDB | https://www.gnu.org/software/gdb/ |
| Python | https://www.python.org/downloads/ |
| Git | https://git-scm.com/ |
| Doxygen | https://www.doxygen.nl/download.html |

### Pre-built Cross-Compiler Binaries

| Source | Platform | Link |
|--------|----------|------|
| OSDev | Windows | https://github.com/lordmilko/i686-elf-tools/releases |
| OSDev | Linux | https://github.com/osdev.org/builds |
| GCC ARM | All | https://developer.arm.com/tools-and-software/open-source-software/gnu-toolchain |

---

## 📋 Environment Variables

### Recommended Configuration

```bash
# ~/.bashrc or ~/.zshrc

# Cross-compiler path (Linux/macOS)
export PATH="$HOME/opt/x86_64-elf/bin:$PATH"

# QEMU path (Windows)
export PATH="/c/Program Files/qemu:$PATH"

# SecureOS-64 project
export SECUREOS_PROJECT="$HOME/projects/secure-os-64bit"
export PATH="$SECUREOS_PROJECT/tools:$PATH"

# Python
export PYTHONPATH="$SECUREOS_PROJECT/scripts:$PYTHONPATH"
```

---

## 🆘 Troubleshooting

### Common Installation Issues

**Issue**: "x86_64-elf-gcc: command not found"
```bash
# Solution: Add to PATH or check installation
export PATH="$HOME/opt/x86_64-elf/bin:$PATH"
which x86_64-elf-gcc
```

**Issue**: "nasm: command not found"
```bash
# Solution: Install nasm
apt install nasm  # Linux
brew install nasm # macOS
```

**Issue**: "QEMU not found"
```bash
# Solution: Install QEMU
apt install qemu-system-x86  # Linux
brew install qemu             # macOS
```

**Issue**: "Permission denied" on Linux
```bash
# Solution: Add user to KVM group
sudo usermod -a -G kvm $USER
newgrp kvm
```

---

## 📞 Support

For issues with software installation:
1. Check [SETUP.md](SETUP.md) for detailed instructions
2. Visit official software documentation
3. Search OSDev.org forums
4. Open an issue on the project repository

---

**Document Version**: 1.0
**Last Updated**: 2026-04-21
**Status**: Complete
