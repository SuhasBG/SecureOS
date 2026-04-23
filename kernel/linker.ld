/* SecureOS-64 Kernel Linker Script
   x86-64 memory layout and section definitions */

ENTRY(kernel_main)

/* Memory layout for x86-64 kernel
   0x0000000000000000 - 0x00007FFFFFFFFFFF: User space (127TB)
   0xFFFF800000000000 - 0xFFFFFFFFFFFFFFFF: Kernel space (128TB)
   0xFFFFFF8000000000: Kernel code/data start
*/

SECTIONS
{
    /* Kernel starts at 0x100000 for QEMU compatibility */
    . = 0xFFFFFF8000100000;
    
    /* Boot code - must be first */
    .boot : AT(0x100000) {
        *(.boot)
        *(.boot.*)
    }
    
    /* Read-only sections (code, constants) */
    .text : {
        *(.text)
        *(.text.*)
        *(.gnu.linkonce.t.*)
        *(.rodata)
        *(.rodata.*)
        *(.gnu.linkonce.r.*)
    }
    
    /* Read-write data sections */
    .data : {
        *(.data)
        *(.data.*)
        *(.gnu.linkonce.d.*)
    }
    
    /* Uninitialized data (BSS) */
    .bss : {
        *(.bss)
        *(.bss.*)
        *(.gnu.linkonce.b.*)
        *(COMMON)
    }
    
    /* Debug information */
    .debug_info 0 : { *(.debug_info) }
    .debug_abbrev 0 : { *(.debug_abbrev) }
    .debug_line 0 : { *(.debug_line) }
    .debug_str 0 : { *(.debug_str) }
    .debug_loc 0 : { *(.debug_loc) }
    .debug_ranges 0 : { *(.debug_ranges) }
    
    /* Discard symbols we don't need */
    /DISCARD/ : {
        *(.note)
        *(.comment)
        *(.rel.*)
        *(.rela.*)
    }
}
