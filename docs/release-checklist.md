# Release Checklist (v0.2-alpha)

1. Sync branch and verify no uncommitted generated artifacts.
2. Run `make clean`.
3. Run `make release`.
4. Run `make run` and verify shell prompt is reachable.
5. Run `smoke` command in shell and confirm `smoke: PASS`.
6. Run `make debug` and verify QEMU starts with gdb stub.
7. Verify `dist/axos-v0.2-alpha` contains:
   - `axos.img`
   - `fs.img`
   - `boot.bin`
   - `kernel.bin`
   - `kernel.elf`
   - `SHA256SUMS`
8. Validate checksums from `SHA256SUMS`.
9. Ensure CI build workflow is green on target commit.
10. Re-check README and known limitations for drift from actual behavior.
11. Tag and publish release artifact from `dist/axos-v0.2-alpha`.
