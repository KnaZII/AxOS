#include "kernel.h"
#include "console.h"
#include "keyboard.h"
#include "string.h"
#include "serial.h"
#include "fat.h"
#include "vfs.h"
#include "idt.h"
#include "pic.h"
#include "pit.h"
#include "task.h"
#include "paging.h"
#include "syscall.h"
#include "gdt.h"
#include "exec.h"
#include "klog.h"
#include "smoke.h"

#define ENABLE_DEMO_TASKS 0
#ifndef AXOS_TEST_MODE
#define AXOS_TEST_MODE 0
#endif

FatFs g_fat;
Vfs g_vfs;

static void vim_editor(const char* name);
void process_command(const char* cmd);

void print_banner() {
    console_clear();

    console_set_color(VGA_COLOR_LIGHT_BLUE);
    console_print("+------------------------------------------------------------------------------+\n");

    console_set_color(VGA_COLOR_LIGHT_GREEN);
    console_print("  ______     __  __     ______     ______    \n");
    console_print(" /\\  __ \\   /\\_\\_\\_\\   /\\  __ \\   /\\  ___\\   \n");
    console_print(" \\ \\  __ \\  \\/_\\/\\_\\/_  \\ \\ \\/\\ \\  \\ \\___  \\  \n");
    console_print("  \\ \\_\\ \\_\\   /\\_\\/\\_\\  \\ \\_____\\  \\/\\_____\\ \n");
    console_print("   \\/_/\\/_/   \\/_/\\/_/   \\/_____/   \\/_____/\n");

    console_set_color(VGA_COLOR_LIGHT_BLUE);
    console_print("+------------------------------------------------------------------------------+\n");

    console_set_color(VGA_COLOR_LIGHT_GREY);
    console_print("Добро пожаловать в AxOS!\n");
    console_print("Введите 'help' для списка команд.\n");
    console_print("Используйте 'clear' для перерисовки стартового экрана.\n\n");
}

void kernel_main() __attribute__((externally_visible));
void kernel_main() {
    serial_init();
    klog_set_serial_ready(1);
    klog_info("вход в ядро");

    klog_info("инициализация консоли");
    console_init();
    klog_set_console_ready(1);

    klog_info("инициализация клавиатуры");
    keyboard_init();

    klog_info("инициализация gdt");
    gdt_init();

    klog_info("инициализация idt");
    idt_init();

    klog_info("инициализация pic");
    pic_remap();

    klog_info("инициализация pit");
    pit_init(100);

    klog_info("инициализация paging");
    paging_init();

    klog_info("инициализация syscall");
    syscall_init();
    syscall_setup_idt();

    klog_info("инициализация tasking");
    task_init();
    task_register_kernel();

#if ENABLE_DEMO_TASKS
    extern void task_demo1();
    extern void task_demo2();
    task_create(task_demo1);
    task_create(task_demo2);
#endif

    __asm__ volatile("sti");

    klog_info("инициализация fs/vfs/fat");
    if (!fat_mount(&g_fat)) {
        kpanic("не удалось смонтировать FAT");
    }
    vfs_init_fat(&g_vfs, &g_fat);

#if AXOS_TEST_MODE
    if (!smoke_run_runtime(&g_fat, &g_vfs, 1)) {
        kpanic("smoke-проверка рантайма не пройдена");
    }
#endif

    klog_info("запуск shell");
    print_banner();
    console_print("> ");
    command_loop();
}

void task_demo1(){
    while(1){
        console_print("[T1]\n");
        task_sleep_ms(500);
    }
}

void task_demo2(){
    while(1){
        console_print("[T2]\n");
        task_sleep_ms(1000);
    }
}

void command_loop() {
    char buffer[128];
    int len = 0;
    while (1) {
        char c = keyboard_getchar();
        if (c == '\r' || c == '\n') {
            console_print("\n");
            buffer[len] = '\0';
            process_command(buffer);
            len = 0;
            console_print("> ");
        } else if (c == '\b') {
            if (len > 0) {
                len--; 
                console_putchar('\b');
            }
        } else {
            if (len < (int)sizeof(buffer) - 1) {
                buffer[len++] = c;
                console_putchar(c);
            }
        }
    }
}

void show_help() {
    console_print("Доступные команды:\n");
    console_print("  help       - показать эту справку\n");
    console_print("  version    - показать версию ядра\n");
    console_print("  about      - информация о системе\n");
    console_print("  clear      - очистить экран\n");
    console_print("  ping       - тестовая команда\n");
    console_print("  ls         - список файлов в корне\n");
    console_print("  cat NAME   - показать содержимое файла\n");
    console_print("  touch NAME - создать пустой файл\n");
    console_print("  vim NAME   - редактирование (I: вставка, ESC: сохранить+выход)\n");
    console_print("  exec NAME  - загрузить и запустить ELF в пользовательском режиме\n");
    console_print("  smoke      - запустить smoke-проверки рантайма\n");
}

void show_version() {
    console_print("AxOS v0.1 (демо)\n");
}

void show_about() {
    console_print("AxOS: ранняя x86 alpha ОС для экспериментов\n");
}

void ping_command() {
    console_print("ПОНГ\n");
}

void simple_keyboard_test() {
    console_print("Тест клавиатуры: нажмите любую клавишу (ESC для выхода)\n");
    
    while (1) {
        if (inb(0x64) & 1) {
            uint8_t scancode = inb(0x60);
            
            if (!(scancode & 0x80)) {
                console_print("Нажата клавиша: сканкод ");
                console_print_hex(scancode);
                console_print("\n");
                
                if (scancode == 0x01) {
                    console_print("ESC нажат, выходим...\n");
                    break;
                }
            }
        }
        
        for (volatile int i = 0; i < 100000; i++) {
            __asm__("nop");
        }
    }
    
    console_print("Тест клавиатуры завершён.\n");
}

void delay(int ms) {
    for (volatile int i = 0; i < ms * 10000; i++) {
        __asm__("nop");
    }
}

static void vim_editor(const char* name){
    static char buf[32768];
    uint32_t len=0;
    VfsFile f;
    console_clear();
    console_set_color(VGA_COLOR_LIGHT_BLUE);
    console_print("+------------------------- AxOS VIM --------------------------+\n");
    console_set_color(VGA_COLOR_LIGHT_GREY);
    if(vfs_open(&g_vfs,name,&f)){
        uint32_t sz=f.file.size; if(sz>sizeof(buf)) sz=sizeof(buf);
        if(vfs_read(&g_vfs,&f,buf,sz)) { len=sz; for(uint32_t i=0;i<len;i++) console_putchar(buf[i]); }
    }
    console_print("\n[Нормальный режим] Нажмите I для вставки, ESC для сохранения и выхода\n");
    int insert=0; int esc_once=0;
    while(1){
        char c = keyboard_getchar();
        if(!insert){
            if(c=='I' || c=='i'){ insert=1; esc_once=0; console_print("-- ВСТАВКА --\n"); continue; }
            if(c==27){ if(esc_once){
                    if(!vfs_write_file(&g_vfs,name,buf,len)) console_print("ошибка сохранения\n");
                    console_set_color(VGA_COLOR_LIGHT_BLUE);
                    console_print("\n+------------------------- Сохранено --------------------------+\n");
                    return;
                } else { esc_once=1; console_print("(ESC)\n"); }
                continue;
            }
            esc_once=0;
        } else {
            if(c==27){ insert=0; console_print("\n-- НОРМАЛЬНЫЙ РЕЖИМ --\n"); continue; }
            if(c=='\b'){ if(len>0){ len--; console_putchar('\b'); } continue; }
            if(len<sizeof(buf)-1){ buf[len++]=c; console_putchar(c);} 
        }
    }
}

void process_command(const char* cmd) {
    if (strlen(cmd) == 0) {
        return;
    }
    if (strcmp(cmd, "help") == 0) {
        show_help();
    } else if (strcmp(cmd, "version") == 0) {
        show_version();
    } else if (strcmp(cmd, "about") == 0) {
        show_about();
    } else if (strcmp(cmd, "clear") == 0) {
        console_clear();
        print_banner();
    } else if (strcmp(cmd, "ping") == 0) {
        ping_command();
    } else if (strcmp(cmd, "ls") == 0) {
        vfs_ls_root(&g_vfs);
    } else if ((strlen(cmd) > 3) && cmd[0]=='c' && cmd[1]=='a' && cmd[2]=='t' && (cmd[3]==' ' || cmd[3]=='\t')) {
        const char* name = cmd + 4;
        while (*name==' ' || *name=='\t') name++;
        char fname[64];
        int i = 0;
        while (name[i] && name[i] != ' ' && name[i] != '\t') { if (i<63) { fname[i] = name[i]; i++; } else { break; } }
        fname[i] = '\0';
        if (i == 0) {
            console_print("использование: cat NAME\n");
        } else {
            VfsFile f;
            if (vfs_open(&g_vfs, fname, &f)) {
                static char buf[32768];
                uint32_t sz = f.file.size;
                if (sz > sizeof(buf)) sz = sizeof(buf);
                if (vfs_read(&g_vfs, &f, buf, sz)) {
                    for (uint32_t j = 0; j < sz; j++) console_putchar(buf[j]);
                    console_print("\n");
                } else {
                    console_print("ошибка чтения\n");
                }
            } else {
                console_print("не найдено\n");
            }
        }
    } else if ((strlen(cmd) > 3) && cmd[0]=='v' && cmd[1]=='i' && cmd[2]=='m' && (cmd[3]==' ' || cmd[3]=='\t')) {
        const char* name = cmd + 4; while (*name==' '||*name=='\t') name++;
        char fname[64]; int i=0; while(name[i] && name[i]!=' ' && name[i]!='\t'){ if(i<63){fname[i]=name[i]; i++;} else break; } fname[i]='\0';
        if(i==0){ console_print("использование: vim NAME\n"); }
        else { vim_editor(fname); }
    } else if ((strlen(cmd) > 5) && cmd[0]=='t' && cmd[1]=='o' && cmd[2]=='u' && cmd[3]=='c' && cmd[4]=='h' && (cmd[5]==' ' || cmd[5]=='\t')) {
        const char* name = cmd + 6; while (*name==' '||*name=='\t') name++;
        char fname[64]; int i=0; while(name[i] && name[i]!=' ' && name[i]!='\t'){ if(i<63){fname[i]=name[i]; i++;} else break; } fname[i]='\0';
        if(i==0){ console_print("использование: touch NAME\n"); }
        else { VfsFile nf; if(vfs_create(&g_vfs,fname,0,&nf)) console_print("создано\n"); else console_print("ошибка создания\n"); }
    } else if ((strlen(cmd) > 4) && cmd[0]=='e' && cmd[1]=='x' && cmd[2]=='e' && cmd[3]=='c' && (cmd[4]==' ' || cmd[4]=='\t')) {
        const char* name = cmd + 5; while(*name==' '||*name=='\t') name++;
        char fname[64]; int i=0; while(name[i] && name[i]!=' ' && name[i]!='\t'){ if(i<63){fname[i]=name[i]; i++;} else break; } fname[i]='\0';
        if(i==0){ console_print("использование: exec NAME\n"); }
        else { if(!exec(fname)) console_print("ошибка выполнения exec\n"); }
    } else if (strcmp(cmd, "smoke") == 0) {
        if (smoke_run_runtime(&g_fat, &g_vfs, 1)) {
            console_print("smoke: успех\n");
        } else {
            console_print("smoke: ошибка\n");
        }
    } else {
        console_print("Неизвестная команда. Введите 'help'\n");
    }
}
