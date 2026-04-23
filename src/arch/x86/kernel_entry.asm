[BITS 32]

%ifdef C_SYMBOL_PREFIX
extern _kernel_main
extern _serial_init
extern _klog_boot_handoff
%define KERNEL_MAIN _kernel_main
%define SERIAL_INIT _serial_init
%define KLOG_BOOT_HANDOFF _klog_boot_handoff
%else
extern kernel_main
extern serial_init
extern klog_boot_handoff
%define KERNEL_MAIN kernel_main
%define SERIAL_INIT serial_init
%define KLOG_BOOT_HANDOFF klog_boot_handoff
%endif

global _start
_start:
    mov esp, 0x90000

    call SERIAL_INIT
    call KLOG_BOOT_HANDOFF
    call KERNEL_MAIN
    
    cli
    hlt

hang:
    hlt
    jmp hang
