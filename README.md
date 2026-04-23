# AxOS

AxOS is an early x86 systems-lab OS (v0.2-alpha track), focused on reproducible build/run/release workflow.

This repository is intentionally scoped to a bootable, inspectable alpha system, not a full desktop OS.

## Current Scope

What is working (stable for alpha):

- 16-bit bootloader + 32-bit kernel boot path.
- VGA text console and keyboard input.
- Serial-first init/panic logging for early diagnostics.
- Interrupt setup (IDT/IRQ/PIC/PIT) with basic handlers.
- Shell loop with commands: `help`, `version`, `about`, `clear`, `ping`, `ls`, `cat`, `touch`, `vim`, `exec`, `smoke`.
- FAT-based root filesystem image (`fs.img`) with basic VFS operations.
- Portable build targets: `make`, `make run`, `make debug`, `make clean`, `make release`.

Experimental:

- `exec` user-mode ELF path.
- Single-user paging context lifecycle for `exec`.
- Paging/tasking behavior under longer sessions.
- FAT write/update robustness across complex edit flows.

Not supported in v0.2-alpha:

- GUI, networking, package manager, USB, audio.
- Production-grade process isolation and security model.

## Requirements

- `make`
- `gcc` with 32-bit support (`-m32`)
- `nasm`
- `objcopy` (from binutils)
- `python3` (Linux) or `python` (Windows)
- `qemu-system-i386`

Tool overrides are supported via make variables and environment:

```bash
make CC=i686-elf-gcc LD=i686-elf-gcc AS=nasm QEMU=qemu-system-i386 PYTHON=python3
```

## Build

```bash
make
```

Build outputs are generated in `build/`:

- `build/boot.bin`
- `build/kernel.elf`
- `build/kernel.bin`
- `build/axos.img`
- `build/fs.img`

## Run

```bash
make run
```

After boot, AxOS enters shell prompt `>`. Minimal real usage scenario:

1. `help`
2. `ls`
3. `touch NOTE.TXT`
4. `vim NOTE.TXT` (I = insert, ESC twice = save+quit)
5. `cat NOTE.TXT`

## Debug

```bash
make debug
```

Starts QEMU with gdb stub (`-s -S`).

## Runtime Smoke Checks

In shell:

```text
smoke
```

This runs short runtime checks (IDT/PIC/PIT/paging/tasking + FAT/VFS basic regression path).

Optional boot-time auto-smoke mode:

```bash
make KERNEL_TEST=1 run
```

## Release Artifacts

```bash
make release
```

Artifacts are staged in `dist/axos-v0.2-alpha/` with `SHA256SUMS`.

## Platform Notes

Linux (Ubuntu example):

```bash
sudo apt-get update
sudo apt-get install -y make gcc gcc-multilib nasm binutils qemu-system-x86 python3
make release
```

Windows:

- Use a shell environment with GNU Make + GCC + NASM + QEMU + Python in `PATH` (for example MSYS2/MinGW or WSL).
- Prefer `i686-elf` cross-toolchain for cleaner freestanding linking diagnostics.
- Then run the same targets: `make`, `make run`, `make debug`, `make release`.

## Repository Layout

```text
AxOS/
├── src/
│   ├── arch/x86/      # boot and interrupt assembly
│   ├── kernel/        # core kernel subsystems and shell
│   ├── drivers/       # console, keyboard, serial, disk
│   ├── fs/            # FAT + VFS
│   └── lib/           # freestanding libc-like helpers
├── include/           # kernel headers
├── scripts/           # build hygiene scripts (clean/release)
├── docs/              # alpha contract, checklist, limitations
├── .github/workflows/ # CI build pipeline
├── create_image.py    # image builder (axos.img + fs.img)
├── linker.ld
└── Makefile
```

## Alpha Contract and Limitations

- Alpha contract: `docs/alpha-contract-v0.2.md`
- Known limitations: `docs/known-limitations.md`
- Release checklist: `docs/release-checklist.md`
