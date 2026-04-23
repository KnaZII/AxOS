from __future__ import annotations

import argparse
import shutil
from pathlib import Path


LEGACY_FILES = (
    "axos.img",
    "fs.img",
    "boot.bin",
    "kernel.bin",
    "kernel.elf",
    "calc.bin",
    "calc.elf",
)


def remove_path(path: Path) -> None:
    if path.is_dir():
        shutil.rmtree(path, ignore_errors=True)
        return
    if path.exists():
        path.unlink()


def main() -> int:
    parser = argparse.ArgumentParser(description="Удалить сгенерированные артефакты AxOS.")
    parser.add_argument("--build-dir", default="build")
    parser.add_argument("--dist-dir", default="dist")
    args = parser.parse_args()

    root = Path(".").resolve()

    remove_path(root / args.build_dir)
    remove_path(root / args.dist_dir)
    remove_path(root / "__pycache__")

    for legacy in LEGACY_FILES:
        remove_path(root / legacy)

    for obj in root.rglob("*.o"):
        remove_path(obj)

    for pyc in root.rglob("*.pyc"):
        remove_path(pyc)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
