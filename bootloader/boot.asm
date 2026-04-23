; SecureOS-64 Bootloader
; x86-64 UEFI-compatible bootloader
; This bootloader initializes the CPU and transitions to 64-bit mode

[BITS 16]
[ORG 0x7C00]

; ==============================================================================
; BIOS Boot Sector - 16-bit Real Mode Entry Point
; ==============================================================================

boot_start:
    ; Disable interrupts
    cli
    
    ; Save boot drive
    mov [boot_drive], dl
    
    ; Setup stack (stack grows downward)
    mov ax, 0x0000
    mov ss, ax
    mov esp, 0x7C00
    
    ; Setup data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    ; Enable A20 gate (allows access to >1MB memory)
    call enable_a20
    
    ; Load GDT (Global Descriptor Table)
    lgdt [gdt_descriptor]
    
    ; Enter protected mode (32-bit)
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    
    ; Far jump to 32-bit code (selector 0x08, offset protected_mode)
    jmp 0x08:protected_mode

; ==============================================================================
; A20 Gate Enable - Enable memory access beyond 1MB
; ==============================================================================

enable_a20:
    ; Method 1: Using Fast A20 Gate (keyboard controller)
    
    mov al, 0xAD           ; Disable keyboard
    out 0x64, al
    
    xor ax, ax
.wait1:
    in al, 0x64
    test al, 2
    jnz .wait1
    
    mov al, 0xD0           ; Read output port
    out 0x64, al
    
.wait2:
    in al, 0x64
    test al, 1
    jz .wait2
    
    in al, 0x60
    mov cl, al
    
    xor ax, ax
.wait3:
    in al, 0x64
    test al, 2
    jnz .wait3
    
    mov al, 0xD1           ; Write output port
    out 0x64, al
    
.wait4:
    in al, 0x64
    test al, 2
    jnz .wait4
    
    mov al, cl
    or al, 2               ; Set A20 bit
    out 0x60, al
    
.wait5:
    in al, 0x64
    test al, 2
    jnz .wait5
    
    mov al, 0xAE           ; Enable keyboard
    out 0x64, al
    
    xor ax, ax
.wait6:
    in al, 0x64
    test al, 2
    jnz .wait6
    
    ret

; ==============================================================================
; 32-bit Protected Mode
; ==============================================================================

[BITS 32]

protected_mode:
    ; Setup data segment registers
    mov ax, 0x10           ; Data segment (GDT selector 2)
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    
    ; Setup stack
    mov esp, 0x90000      ; Stack at 576KB
    
    ; Load kernel (for now, just load into memory at 0x100000)
    ; In production, would read from disk using BIOS int 0x13
    ; For prototype, assume kernel code follows bootloader
    
    ; Prepare for long mode:
    ; 1. Setup paging (identity mapping)
    
    call setup_paging
    
    ; 2. Set EFER.LME (Long Mode Enable)
    mov ecx, 0xC0000080   ; EFER MSR
    rdmsr
    or eax, 0x00000100    ; LME bit
    wrmsr
    
    ; 3. Enable paging (CR0.PG)
    mov eax, cr0
    or eax, 0x80000000    ; PG bit
    mov cr0, eax
    
    ; 4. Load 64-bit GDT
    lgdt [gdt_descriptor_64]
    
    ; 5. Far jump to 64-bit mode
    jmp 0x08:long_mode_entry

; ==============================================================================
; Setup Paging - Create identity-mapped page tables
; ==============================================================================

setup_paging:
    ; Page table directory at 0x1000
    ; Page directory pointer table (PDPT) at 0x2000
    ; Page directory table (PD) at 0x3000
    
    ; Clear PML4 table
    mov eax, 0x2000
    mov cr3, eax
    
    mov eax, 0x1000
    mov dword [0x1000], eax
    or dword [0x1000], 3  ; Present + Writable
    
    ; Setup PDPT
    mov eax, 0x3000
    mov dword [0x2000], eax
    or dword [0x2000], 3
    
    ; Setup PD - map 2MB pages to cover 4GB
    mov ecx, 512
    mov eax, 3            ; Present + Writable
    mov edi, 0x3000
    
.pdpt_loop:
    mov dword [edi], eax
    or dword [edi], 0x80  ; PS bit (2MB pages)
    add eax, 0x200000     ; Next 2MB page
    add edi, 8
    loop .pdpt_loop
    
    ret

; ==============================================================================
; 64-bit Long Mode Entry
; ==============================================================================

[BITS 64]

long_mode_entry:
    ; Setup data segment registers
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    
    ; Setup 64-bit stack
    mov rsp, 0x90000
    
    ; Load kernel from memory
    ; Assume kernel is loaded at 0x100000
    
    ; Jump to kernel entry point
    mov rax, 0x100000
    jmp rax
    
    ; Should never reach here
    hlt

; ==============================================================================
; Global Descriptor Table (GDT) - 32-bit
; ==============================================================================

align 16
gdt_start:
    ; Null descriptor (must be first)
    dq 0x0
    
    ; Code segment (32-bit) - selector 0x08
    dq 0x00cf9a000000ffff
    
    ; Data segment (32-bit) - selector 0x10
    dq 0x00cf92000000ffff
    
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; Size - 1
    dd gdt_start                ; Offset

; ==============================================================================
; Global Descriptor Table (GDT) - 64-bit
; ==============================================================================

align 16
gdt_64_start:
    ; Null descriptor
    dq 0x0
    
    ; Code segment (64-bit) - selector 0x08
    dq 0x00209a0000000000
    
    ; Data segment (64-bit) - selector 0x10
    dq 0x0000920000000000
    
gdt_64_end:

gdt_descriptor_64:
    dw gdt_64_end - gdt_64_start - 1
    dq gdt_64_start

; ==============================================================================
; Data Section
; ==============================================================================

boot_drive: db 0

; ==============================================================================
; Boot Sector Signature (required for MBR boot)
; ==============================================================================

; Pad to 510 bytes and add boot signature
times 510 - ($ - $$) db 0
dw 0xAA55  ; Boot signature
