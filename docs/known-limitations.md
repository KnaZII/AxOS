# Known Limitations (v0.2-alpha)

## Build/Toolchain

- AxOS expects 32-bit capable x86 toolchain (`-m32`) and NASM.
- Build output is raw disk images; there is no installer package yet.
- MinGW host linker can print PE image-base warnings for freestanding kernel linking; `i686-elf-*` toolchain is preferred.

## Runtime

- No networking, USB, audio, or GUI stack.
- No persistence guarantees beyond current FAT image behavior.
- Kernel fault path is fail-fast (`panic`) and not recovery-oriented.
- Runtime diagnostics are serial-first, but still minimal (no structured trace buffer).

## Shell/Userland

- Shell parser is minimal; no pipelines, history, or job control.
- `exec` path is experimental and can fail depending on ELF layout.
- Current paging path supports a single user PD context; concurrent user processes are not supported.
- No process isolation guarantees comparable to production OS kernels.

## Debugging/Observability

- Primary observability is serial logs, VGA output, and gdb stub via QEMU.
- No persistent log storage and no structured event schema yet.
