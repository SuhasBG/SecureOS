#!/bin/bash

# SecureOS-64 QEMU Virtualization Setup Script
# Sets up and runs the operating system in QEMU emulator

set -e

# ============================================================================
# Configuration
# ============================================================================

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KERNEL="${PROJECT_ROOT}/build/kernel.elf"
QEMU_CMD="qemu-system-x86_64"

# QEMU settings
RAM_SIZE="512M"
CPU_COUNT="2"
ENABLE_KVM="true"
ENABLE_MONITOR="true"
ENABLE_SERIAL="true"
ENABLE_GDB="false"
GDB_PORT="1234"

# ============================================================================
# Functions
# ============================================================================

print_header() {
    echo ""
    echo "=========================================="
    echo "SecureOS-64 QEMU Virtualization"
    echo "=========================================="
    echo ""
}

check_qemu() {
    echo "[SETUP] Checking QEMU installation..."
    
    if ! command -v $QEMU_CMD &> /dev/null; then
        echo "[ERROR] QEMU not found!"
        echo "[ERROR] Install QEMU or add to PATH"
        exit 1
    fi
    
    QEMU_VERSION=$($QEMU_CMD --version | head -1)
    echo "[SETUP] Found: $QEMU_VERSION"
}

check_kernel() {
    echo "[SETUP] Checking kernel binary..."
    
    if [ ! -f "$KERNEL" ]; then
        echo "[ERROR] Kernel not found at: $KERNEL"
        echo "[ERROR] Build kernel first with: make kernel"
        exit 1
    fi
    
    KERNEL_SIZE=$(stat -f%z "$KERNEL" 2>/dev/null || stat -c%s "$KERNEL" 2>/dev/null)
    echo "[SETUP] Kernel: $KERNEL ($KERNEL_SIZE bytes)"
}

build_qemu_command() {
    echo "[SETUP] Building QEMU command..."
    
    QEMU_ARGS=(
        "-m" "$RAM_SIZE"              # Memory
        "-smp" "$CPU_COUNT"            # CPU cores
        "-kernel" "$KERNEL"            # Kernel binary
        "-append" "console=ttyS0"      # Kernel arguments
        "-serial" "stdio"              # Serial output to terminal
    )
    
    # KVM acceleration (Linux only)
    if [ "$ENABLE_KVM" = "true" ] && [ "$(uname)" = "Linux" ]; then
        if [ -c /dev/kvm ]; then
            QEMU_ARGS+=("-enable-kvm")
            echo "[SETUP] KVM acceleration enabled"
        else
            echo "[SETUP] KVM not available, running in software emulation"
        fi
    fi
    
    # GDB debugging
    if [ "$ENABLE_GDB" = "true" ]; then
        QEMU_ARGS+=(
            "-gdb" "tcp::$GDB_PORT"
            "-S"
        )
        echo "[SETUP] GDB debugging enabled on port $GDB_PORT"
    fi
    
    # Monitor for QEMU control
    if [ "$ENABLE_MONITOR" = "true" ]; then
        QEMU_ARGS+=(
            "-monitor" "stdio"
        )
        echo "[SETUP] QEMU monitor enabled"
    fi
    
    # Additional debugging
    QEMU_ARGS+=(
        "-d" "int"                    # Log interrupts
    )
}

run_qemu() {
    echo "[QEMU] Starting emulator..."
    echo "[QEMU] Press Ctrl+A then X to exit"
    echo ""
    echo "=========================================="
    echo ""
    
    "$QEMU_CMD" "${QEMU_ARGS[@]}"
}

# ============================================================================
# Command-Line Argument Parsing
# ============================================================================

parse_args() {
    while [[ $# -gt 0 ]]; do
        case $1 in
            --ram)
                RAM_SIZE="$2"
                shift 2
                ;;
            --cpus)
                CPU_COUNT="$2"
                shift 2
                ;;
            --gdb)
                ENABLE_GDB="true"
                if [ ! -z "$2" ] && [[ $2 =~ ^[0-9]+$ ]]; then
                    GDB_PORT="$2"
                    shift 2
                else
                    shift
                fi
                ;;
            --no-kvm)
                ENABLE_KVM="false"
                shift
                ;;
            --no-monitor)
                ENABLE_MONITOR="false"
                shift
                ;;
            -h|--help)
                show_help
                exit 0
                ;;
            *)
                echo "[ERROR] Unknown option: $1"
                show_help
                exit 1
                ;;
        esac
    done
}

show_help() {
    cat << EOF
SecureOS-64 QEMU Runner

Usage: $0 [options]

Options:
    --ram SIZE          Memory size (default: 512M)
                       Examples: 256M, 1G, 2G
    
    --cpus COUNT        Number of CPUs (default: 2)
                       Examples: 1, 2, 4, 8
    
    --gdb [PORT]       Enable GDB debugging on port (default: 1234)
    
    --no-kvm           Disable KVM acceleration
    
    --no-monitor       Disable QEMU monitor
    
    -h, --help         Show this help message

Examples:
    $0                          # Run with defaults
    $0 --ram 1G --cpus 4       # Run with 1GB RAM, 4 CPUs
    $0 --gdb                   # Run with GDB debugging
    $0 --no-kvm                # Run without KVM (software emulation)

To use GDB debugging:
    1. Run: $0 --gdb
    2. In another terminal: gdb $KERNEL
    3. In GDB: target remote localhost:1234
    4. In GDB: continue

Key Combinations in QEMU:
    Ctrl+A, X               Exit QEMU
    Ctrl+A, C               Enter monitor
    Ctrl+A, H               Show help

EOF
}

# ============================================================================
# Main Execution
# ============================================================================

main() {
    print_header
    
    # Parse command-line arguments
    parse_args "$@"
    
    # Check prerequisites
    check_qemu
    check_kernel
    
    # Build QEMU command
    build_qemu_command
    
    # Run QEMU
    run_qemu
}

# Run main if sourced or executed
if [[ "${BASH_SOURCE[0]}" == "${0}" ]]; then
    main "$@"
fi
