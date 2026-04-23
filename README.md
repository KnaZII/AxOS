# AxOS

AxOS — ранняя x86 alpha-ОС для системных экспериментов.  
Текущий приоритет проекта: воспроизводимая сборка, наблюдаемость рантайма и проверяемые smoke-сценарии.

## Что сейчас стабильно для alpha

- 16-битный загрузчик передаёт управление 32-битному ядру.
- Текстовая VGA-консоль и ввод с клавиатуры.
- Базовая инициализация IDT/IRQ/PIC/PIT.
- Serial-first диагностика и panic-путь с понятными сообщениями.
- Командная оболочка с командами: `help`, `version`, `about`, `clear`, `ping`, `ls`, `cat`, `touch`, `vim`, `exec`, `smoke`.
- FAT/VFS базового уровня (`ls`, `cat`, `touch`, `vim`) на `fs.img`.
- Цели сборки: `make`, `make run`, `make debug`, `make clean`, `make release`.

## Что остаётся экспериментальным

- `exec` (загрузка ELF в пользовательский режим).
- Жизненный цикл пользовательского контекста paging (сейчас только один контекст одновременно).
- Надёжность пути записи FAT в длинных/сложных сценариях.
- Стабильность ABI системных вызовов и пользовательского режима.

## Что не входит в v0.2-alpha

- GUI, сеть, пакетный менеджер, USB, аудио.
- Полноценная изоляция процессов уровня production-ОС.

## Требования

- `make`
- `gcc` с поддержкой `-m32`
- `nasm`
- `objcopy` (binutils)
- `python3` (Linux) или `python` (Windows)
- `qemu-system-i386`

Рекомендуемый профиль инструментов сборки: см. [docs/toolchain-profile.md](docs/toolchain-profile.md).

## Сборка

```bash
make
```

Артефакты появляются в каталоге `build/`:

- `build/boot.bin`
- `build/kernel.elf`
- `build/kernel.bin`
- `build/axos.img`
- `build/fs.img`

## Запуск

```bash
make run
```

После загрузки появится приглашение `>`.

## Отладка

```bash
make debug
```

Запускает QEMU с gdb-stub (`-s -S`).

## Smoke-проверки рантайма

Внутри командной оболочки:

```text
smoke
```

Проверяются:

- IDT/PIC/PIT/paging/tasking (базовые инварианты),
- FAT/VFS регрессия (list/open/read/reopen/create/re-list).

Для автопроверки на этапе загрузки:

```bash
make KERNEL_TEST=1 run
```

В serial-логе используются явные маркеры:

- `AXOS_SMOKE_RESULT:PASS`
- `AXOS_SMOKE_RESULT:FAIL`

## Релизные артефакты

```bash
make release
```

Пакет формируется в `dist/axos-v0.2-alpha/` вместе с `SHA256SUMS`.

## Платформенные заметки

Linux (пример Ubuntu):

```bash
sudo apt-get update
sudo apt-get install -y make gcc gcc-multilib nasm binutils qemu-system-x86 python3
make release
```

Windows:

- Используйте окружение с GNU Make + GCC + NASM + QEMU + Python в `PATH` (например, MSYS2/MinGW или WSL).
- Для более предсказуемой freestanding-сборки рекомендуется `i686-elf` профиль.

## Структура репозитория

```text
AxOS/
├── src/
│   ├── arch/x86/      # загрузчик и asm-обработчики
│   ├── kernel/        # ядро, shell, smoke, логирование
│   ├── drivers/       # консоль, клавиатура, serial, диск
│   ├── fs/            # FAT + VFS
│   └── lib/           # базовые freestanding-функции
├── include/           # заголовки ядра
├── docs/              # контракт alpha, ограничения, чеклисты, демо
├── scripts/           # служебные build/release скрипты
├── .github/workflows/ # CI
├── create_image.py
├── linker.ld
└── Makefile
```

## Документы проекта

- [Контракт alpha-версии](docs/alpha-contract-v0.2.md)
- [Известные ограничения](docs/known-limitations.md)
- [Чеклист релиза](docs/release-checklist.md)
- [Профиль инструментов сборки](docs/toolchain-profile.md)
- [Демо-сценарий](docs/demo-scenario.md)
