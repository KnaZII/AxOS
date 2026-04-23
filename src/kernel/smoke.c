#include "smoke.h"
#include "klog.h"
#include "idt.h"
#include "pic.h"
#include "pit.h"
#include "paging.h"
#include "task.h"
#include "string.h"
#include "console.h"
#include "serial.h"

static int smoke_check_core(FatFs* fat) {
    int ok = 1;

    if (!idt_is_initialized()) {
        klog_error("smoke: IDT не инициализирована");
        ok = 0;
    }
    if (!pic_is_initialized()) {
        klog_error("smoke: PIC не инициализирован");
        ok = 0;
    }
    if (!pit_is_initialized() || pit_get_hz() == 0) {
        klog_error("smoke: PIT не инициализирован");
        ok = 0;
    }
    if (!paging_is_initialized() || !paging_is_enabled() || paging_get_kernel_pd() == NULL) {
        klog_error("smoke: проверка paging не пройдена");
        ok = 0;
    }
    if (!task_is_initialized()) {
        klog_error("smoke: подсистема задач не инициализирована");
        ok = 0;
    }
    if (!task_probe_create()) {
        klog_warn("smoke: проба создания задачи не пройдена");
        ok = 0;
    }
    if (!fat || fat->bytes_per_sector == 0 || fat->sectors_per_cluster == 0) {
        klog_error("smoke: FAT не смонтирована");
        ok = 0;
    }

    return ok;
}

static int smoke_check_fs(Vfs* vfs) {
    int ok = 1;
    VfsFile file;
    VfsFile reopened;
    VfsFile created;
    uint8_t header[4];
    uint32_t read_size = sizeof(header);

    if (!vfs) {
        klog_error("smoke: указатель VFS равен NULL");
        return 0;
    }

    klog_info("smoke: список корневого каталога (до)");
    if (!vfs_ls_root(vfs)) {
        klog_warn("smoke: команда ls для корневого каталога не выполнена");
        ok = 0;
    }

    if (!vfs_open(vfs, "CALC.ELF", &file)) {
        klog_warn("smoke: не удалось открыть CALC.ELF");
        ok = 0;
    } else {
        if (file.file.size < read_size) {
            read_size = file.file.size;
        }
        if (read_size > 0) {
            if (!vfs_read(vfs, &file, header, read_size)) {
                klog_warn("smoke: не удалось прочитать CALC.ELF");
                ok = 0;
            } else if (read_size == 4 && !(header[0] == 0x7F && header[1] == 'E' && header[2] == 'L' && header[3] == 'F')) {
                klog_warn("smoke: неверная ELF-сигнатура CALC.ELF");
                ok = 0;
            }
        }

        // Повторное чтение того же файла.
        if (read_size > 0) {
            memset(header, 0, sizeof(header));
            if (!vfs_read(vfs, &file, header, read_size)) {
                klog_warn("smoke: повторное чтение CALC.ELF не удалось");
                ok = 0;
            }
        }
    }

    if (!vfs_create(vfs, "SMOKE.TXT", 0, &created)) {
        klog_warn("smoke: не удалось создать SMOKE.TXT");
        ok = 0;
    }

    if (!vfs_open(vfs, "SMOKE.TXT", &reopened)) {
        klog_warn("smoke: повторное открытие SMOKE.TXT не удалось");
        ok = 0;
    } else if (reopened.file.size != 0) {
        klog_warn("smoke: ожидался пустой SMOKE.TXT");
        ok = 0;
    }

    klog_info("smoke: список корневого каталога (после)");
    if (!vfs_ls_root(vfs)) {
        klog_warn("smoke: команда ls после создания файла не выполнена");
        ok = 0;
    }

    // Повторный ls для регрессии.
    if (!vfs_ls_root(vfs)) {
        klog_warn("smoke: повторная команда ls не выполнена");
        ok = 0;
    }

    return ok;
}

int smoke_run_runtime(FatFs* fat, Vfs* vfs, int include_fs_checks) {
    int ok;

    klog_info("smoke: старт");
    ok = smoke_check_core(fat);
    if (include_fs_checks) {
        ok = smoke_check_fs(vfs) && ok;
    }

    if (ok) {
        klog_info("smoke: успех");
        serial_write("AXOS_SMOKE_RESULT:PASS\r\n");
        return 1;
    }

    klog_error("smoke: ошибка");
    serial_write("AXOS_SMOKE_RESULT:FAIL\r\n");
    return 0;
}
