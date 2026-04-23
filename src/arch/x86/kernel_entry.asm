[BITS 32]

%ifdef C_SYMBOL_PREFIX
extern _kernel_main
%define KERNEL_MAIN _kernel_main
%else
extern kernel_main
%define KERNEL_MAIN kernel_main
%endif

global _start
_start:
    mov esp, 0x90000
    
    call KERNEL_MAIN
    
    cli
    hlt

hang:
    hlt
    jmp hang
