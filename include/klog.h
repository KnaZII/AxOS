#ifndef KLOG_H
#define KLOG_H

#include "kernel.h"

void klog_set_serial_ready(int ready);
void klog_set_console_ready(int ready);

void klog_boot_handoff();
void klog_info(const char* msg);
void klog_warn(const char* msg);
void klog_error(const char* msg);
void klog_hex(const char* prefix, uint32_t value);

void kpanic(const char* msg) __attribute__((noreturn));

#endif
