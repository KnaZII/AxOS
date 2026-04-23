from __future__ import annotations

import argparse
import hashlib
import shutil
from pathlib import Path


ARTIFACTS = ("axos.img", "fs.img", "boot.bin", "kernel.bin", "kernel.elf")


def sha256sum(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as file:
        for chunk in iter(lambda: file.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser(description="Подготовить релизные артефакты AxOS.")
    parser.add_argument("--input-dir", default="build")
    parser.add_argument("--output-dir", default="dist")
    args = parser.parse_args()

    input_dir = Path(args.input_dir)
    output_dir = Path(args.output_dir)
    bundle_dir = output_dir / "axos-v0.2-alpha"

    missing = [name for name in ARTIFACTS if not (input_dir / name).exists()]
    if missing:
        names = ", ".join(missing)
        raise FileNotFoundError(f"Не найдены артефакты сборки в {input_dir}: {names}")

    if bundle_dir.exists():
        shutil.rmtree(bundle_dir)
    bundle_dir.mkdir(parents=True, exist_ok=True)

    checksums = []
    for name in ARTIFACTS:
        src = input_dir / name
        dst = bundle_dir / name
        shutil.copy2(src, dst)
        checksums.append(f"{sha256sum(dst)}  {name}")

    (bundle_dir / "SHA256SUMS").write_text("\n".join(checksums) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
