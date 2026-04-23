#include "smoke.h"
#include "klog.h"
#include "idt.h"
#include "pic.h"
#include "pit.h"
#include "paging.h"
#include "task.h"
#include "string.h"
#include "console.h"

static int smoke_check_core(FatFs* fat) {
    int ok = 1;

    if (!idt_is_initialized()) {
        klog_error("smoke: IDT not initialized");
        ok = 0;
    }
    if (!pic_is_initialized()) {
        klog_error("smoke: PIC not initialized");
        ok = 0;
    }
    if (!pit_is_initialized() || pit_get_hz() == 0) {
        klog_error("smoke: PIT not initialized");
        ok = 0;
    }
    if (!paging_is_initialized() || !paging_is_enabled() || paging_get_kernel_pd() == NULL) {
        klog_error("smoke: paging check failed");
        ok = 0;
    }
    if (!task_is_initialized()) {
        klog_error("smoke: task subsystem not initialized");
        ok = 0;
    }
    if (!task_probe_create()) {
        klog_warn("smoke: task create probe failed");
        ok = 0;
    }
    if (!fat || fat->bytes_per_sector == 0 || fat->sectors_per_cluster == 0) {
        klog_error("smoke: FAT not mounted");
        ok = 0;
    }

    return ok;
}

static int smoke_check_fs(Vfs* vfs) {
    int ok = 1;
    VfsFile file;
    VfsFile created;
    uint8_t header[4];
    uint32_t read_size = sizeof(header);

    if (!vfs) {
        klog_error("smoke: VFS pointer is null");
        return 0;
    }

    klog_info("smoke: fs list root (before)");
    if (!vfs_ls_root(vfs)) {
        klog_warn("smoke: ls root failed");
        ok = 0;
    }

    if (!vfs_open(vfs, "CALC.ELF", &file)) {
        klog_warn("smoke: open CALC.ELF failed");
        ok = 0;
    } else {
        if (file.file.size < read_size) {
            read_size = file.file.size;
        }
        if (read_size > 0) {
            if (!vfs_read(vfs, &file, header, read_size)) {
                klog_warn("smoke: read CALC.ELF failed");
                ok = 0;
            } else if (read_size == 4 && !(header[0] == 0x7F && header[1] == 'E' && header[2] == 'L' && header[3] == 'F')) {
                klog_warn("smoke: CALC.ELF magic mismatch");
                ok = 0;
            }
        }
    }

    if (!vfs_create(vfs, "SMOKE.TXT", 0, &created)) {
        klog_warn("smoke: touch SMOKE.TXT failed");
        ok = 0;
    }

    klog_info("smoke: fs list root (after)");
    if (!vfs_ls_root(vfs)) {
        klog_warn("smoke: ls root after create failed");
        ok = 0;
    }

    return ok;
}

int smoke_run_runtime(FatFs* fat, Vfs* vfs, int include_fs_checks) {
    int ok;

    klog_info("smoke: begin");
    ok = smoke_check_core(fat);
    if (include_fs_checks) {
        ok = smoke_check_fs(vfs) && ok;
    }

    if (ok) {
        klog_info("smoke: PASS");
        return 1;
    }

    klog_error("smoke: FAIL");
    return 0;
}
