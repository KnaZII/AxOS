#include "klog.h"
#include "serial.h"
#include "console.h"
#include "string.h"

static int serial_ready_flag = 0;
static int console_ready_flag = 0;

static void klog_emit(const char* level, const char* msg) {
    if (serial_ready_flag) {
        serial_write("[");
        serial_write(level);
        serial_write("] ");
        serial_write(msg);
        serial_write("\r\n");
    }
}

void klog_set_serial_ready(int ready) {
    serial_ready_flag = ready ? 1 : 0;
}

void klog_set_console_ready(int ready) {
    console_ready_flag = ready ? 1 : 0;
}

void klog_boot_handoff() {
    klog_set_serial_ready(1);
    klog_emit("BOOT", "Передача управления ядру");
}

void klog_info(const char* msg) {
    klog_emit("INFO", msg);
}

void klog_warn(const char* msg) {
    klog_emit("WARN", msg);
}

void klog_error(const char* msg) {
    klog_emit("ERR", msg);
}

void klog_hex(const char* prefix, uint32_t value) {
    char out[11];
    const char* hex = "0123456789ABCDEF";
    out[0] = '0';
    out[1] = 'x';
    for (int i = 0; i < 8; i++) {
        out[2 + i] = hex[(value >> ((7 - i) * 4)) & 0xF];
    }
    out[10] = '\0';

    if (serial_ready_flag) {
        if (prefix && *prefix) {
            serial_write(prefix);
            serial_write("=");
        }
        serial_write(out);
        serial_write("\r\n");
    }
}

void kpanic(const char* msg) {
    if (!serial_ready_flag) {
        serial_init();
        serial_ready_flag = 1;
    }
    klog_emit("PANIC", msg ? msg : "Критическая ошибка");

    if (console_ready_flag) {
        console_set_color(VGA_COLOR_LIGHT_RED);
        console_print("ПАНИКА: ");
        console_print(msg ? msg : "Критическая ошибка");
        console_print("\n");
        console_set_color(VGA_COLOR_LIGHT_GREY);
    }

    __asm__ __volatile__("cli");
    for (;;) {
        __asm__ __volatile__("hlt");
    }
}
