# Known Limitations (v0.2-alpha)

## Build/Toolchain

- AxOS expects 32-bit capable x86 toolchain (`-m32`) and NASM.
- Build output is raw disk images; there is no installer package yet.

## Runtime

- No networking, USB, audio, or GUI stack.
- No persistence guarantees beyond current FAT image behavior.
- Kernel fault handling is diagnostic-first, not recovery-first.

## Shell/Userland

- Shell parser is minimal; no pipelines, history, or job control.
- `exec` path is experimental and can fail depending on ELF layout.
- No process isolation guarantees comparable to production OS kernels.

## Debugging/Observability

- Primary observability is VGA output and gdb stub via QEMU.
- No structured kernel logging backend.
