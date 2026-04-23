# AxOS v0.2-alpha Contract

## Definition of Done

v0.2-alpha is considered done only if all points below are true:

1. Clean clone builds from zero local artifacts (`make clean && make`).
2. `make run` starts AxOS in QEMU without manual path edits.
3. `make debug` starts QEMU with gdb stub (`-s -S`).
4. `make release` produces deterministic artifact set in `dist/axos-v0.2-alpha`.
5. CI (`.github/workflows/build.yml`) passes on default branch.
6. README reflects real behavior and current limitations.
7. Known limitations are documented and kept in sync with code.

## Stable for Alpha

- 16-bit bootloader loads 32-bit kernel from floppy image.
- 32-bit text-mode kernel boots and accepts keyboard input.
- Basic shell command loop works (`help`, `version`, `about`, `clear`, `ping`).
- FAT/VFS root operations are available (`ls`, `cat`, `touch`, `vim`).
- Build, run, debug, clean, release targets are available in Makefile.

## Experimental

- `exec NAME` user-mode ELF loading path.
- Paging/tasking behavior under long-running workloads.
- FAT write/update reliability across multiple edits in one session.
- Syscall/user-mode ABI stability.

## Deferred (Out of Scope for v0.2-alpha)

- GUI/windowing stack.
- Networking stack.
- Package manager.
- USB/audio drivers.
- SMP, advanced memory manager, full process isolation.
- Persistent installer/media tooling beyond raw images.
