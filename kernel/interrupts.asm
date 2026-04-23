; SecureOS-64 Interrupt and Exception Handlers
; x86-64 interrupt service routines (ISRs)

[BITS 64]

; ============================================================================
; Exception Handler Macros
; ============================================================================

; ISR without error code - pushes a dummy error code
%macro ISR_NO_ERROR 1
global isr_%1
isr_%1:
    push 0                  ; Dummy error code
    push %1                 ; Interrupt number
    jmp exception_common
%endmacro

; ISR with error code - CPU already pushed one
%macro ISR_WITH_ERROR 1
global isr_%1
isr_%1:
    push %1                 ; Interrupt number
    jmp exception_common
%endmacro

; ============================================================================
; CPU Exceptions (0-19)
; ============================================================================

; 0: Division by Zero
ISR_NO_ERROR 0

; 1: Debug Exception
ISR_NO_ERROR 1

; 2: NMI Interrupt
ISR_NO_ERROR 2

; 3: Breakpoint
ISR_NO_ERROR 3

; 4: Overflow
ISR_NO_ERROR 4

; 5: Bound Range Exceeded
ISR_NO_ERROR 5

; 6: Invalid Opcode
ISR_NO_ERROR 6

; 7: Device Not Available
ISR_NO_ERROR 7

; 8: Double Fault (has error code)
ISR_WITH_ERROR 8

; 9: Coprocessor Segment Overrun
ISR_NO_ERROR 9

; 10: Invalid TSS
ISR_WITH_ERROR 10

; 11: Segment Not Present
ISR_WITH_ERROR 11

; 12: Stack Segment Fault
ISR_WITH_ERROR 12

; 13: General Protection Fault
ISR_WITH_ERROR 13

; 14: Page Fault
ISR_WITH_ERROR 14

; 15: Reserved
ISR_NO_ERROR 15

; 16: Floating Point Error
ISR_NO_ERROR 16

; 17: Alignment Check
ISR_WITH_ERROR 17

; 18: Machine Check
ISR_NO_ERROR 18

; 19: SIMD Floating Point
ISR_NO_ERROR 19

; ============================================================================
; Common Exception Handler
; ============================================================================

extern exception_handler

exception_common:
    ; Save all registers
    push rbp
    mov rbp, rsp
    
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    
    ; Call C handler with pointer to context
    mov rdi, rsp
    call exception_handler
    
    ; Restore registers
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    
    pop rbp
    
    ; Remove error code and int number from stack
    add rsp, 16
    
    ; Return from interrupt
    iretq

; ============================================================================
; Stub Handler (temporary)
; ============================================================================

global exception_handler
exception_handler:
    ; For now, just return
    ; In future, this will handle the exception
    ret

; ============================================================================
; Hardware Interrupt Stubs (32-47)
; ============================================================================

%macro IRQ 2
global isr_%1
isr_%1:
    push 0
    push %2
    jmp irq_common
%endmacro

; Timer interrupt
IRQ 32, 32

; Keyboard interrupt
IRQ 33, 33

; Serial/COM
IRQ 34, 34
IRQ 35, 35

; Parallel port
IRQ 36, 36
IRQ 37, 37

; Floppy disk
IRQ 38, 38

; Parallel port
IRQ 39, 39

; ATAPI
IRQ 40, 40

; Hard disk 1
IRQ 41, 41

; Hard disk 2
IRQ 42, 42

; Network
IRQ 43, 43

; USB/Sound
IRQ 44, 44
IRQ 45, 45

; FPU/Other
IRQ 46, 46
IRQ 47, 47

; ============================================================================
; Common IRQ Handler
; ============================================================================

extern irq_handler

irq_common:
    ; Save registers
    push rbp
    mov rbp, rsp
    
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    
    ; Call C handler
    mov rdi, rsp
    call irq_handler
    
    ; Restore registers
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    
    pop rbp
    
    ; Remove error code and int number
    add rsp, 16
    
    iretq

global irq_handler
irq_handler:
    ret

; ============================================================================
; System Call Handler (int 0x80 / SYSCALL)
; ============================================================================

global syscall_handler
syscall_handler:
    ; rax = syscall number
    ; rdi = arg1
    ; rsi = arg2
    ; rdx = arg3
    ; r10 = arg4
    ; r8 = arg5
    ; r9 = arg6
    
    ; For now, just return
    ret

; ============================================================================
; Context Switch
; ============================================================================

global switch_context
switch_context:
    ; rdi = from_context (pointer to cpu_context)
    ; rsi = to_context (pointer to cpu_context)
    
    ; Save current context to from_context
    mov [rdi + 0],   rax
    mov [rdi + 8],   rbx
    mov [rdi + 16],  rcx
    mov [rdi + 24],  rdx
    mov [rdi + 32],  rsi
    mov [rdi + 40],  rdi
    mov [rdi + 48],  rbp
    mov [rdi + 56],  rsp
    
    mov [rdi + 64],  r8
    mov [rdi + 72],  r9
    mov [rdi + 80],  r10
    mov [rdi + 88],  r11
    mov [rdi + 96],  r12
    mov [rdi + 104], r13
    mov [rdi + 112], r14
    mov [rdi + 120], r15
    
    ; Load new context from to_context
    mov rax, [rsi + 0]
    mov rbx, [rsi + 8]
    mov rcx, [rsi + 16]
    mov rdx, [rsi + 24]
    mov r8,  [rsi + 64]
    mov r9,  [rsi + 72]
    mov r10, [rsi + 80]
    mov r11, [rsi + 88]
    mov r12, [rsi + 96]
    mov r13, [rsi + 104]
    mov r14, [rsi + 112]
    mov r15, [rsi + 120]
    
    ; Load stack and base pointers last
    mov rbp, [rsi + 48]
    mov rsp, [rsi + 56]
    
    ; Load code segment selector (rdi last because we need it for context)
    mov rdi, [rsi + 40]
    
    ret

; ============================================================================
; Stack Canary Support
; ============================================================================

global __stack_chk_guard
__stack_chk_guard:
    dq 0x28955AABB7D8A7C1  ; Random canary value

global __stack_chk_fail
__stack_chk_fail:
    ; Stack smashing detected
    mov rdi, [rsp + 8]     ; Return address for debugging
    hlt                     ; Halt CPU
    jmp __stack_chk_fail   ; Infinite loop
