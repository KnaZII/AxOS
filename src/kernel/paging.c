#include "paging.h"
#include "string.h"
#include "console.h"

static uint32_t page_directory[1024] __attribute__((aligned(4096)));
static uint32_t first_table[1024] __attribute__((aligned(4096)));

static uint32_t user_pd[1024] __attribute__((aligned(4096)));
static uint32_t user_ft[1024] __attribute__((aligned(4096)));
static int user_pd_in_use = 0;
static int paging_ready = 0;

static uint32_t* make_identity_pd(uint32_t* pd, uint32_t* ft, uint32_t pde_flags) {
    memset(pd, 0, 4096);
    memset(ft, 0, 4096);

    for (uint32_t i = 0; i < 1024; i++) {
        ft[i] = (i * 0x1000) | 0x3;
    }
    pd[0] = ((uint32_t)ft) | pde_flags;
    return pd;
}

void paging_init() {
    make_identity_pd(page_directory, first_table, 0x3);
    __asm__ volatile("mov %0, %%cr3" : : "r"(page_directory));

    uint32_t cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000;
    __asm__ volatile("mov %0, %%cr0" : : "r"(cr0));

    paging_ready = 1;
    console_print("Постраничная память включена (identity 0..4MB)\n");
}

uint32_t* paging_new_pd() {
    if (!paging_ready || user_pd_in_use) {
        return NULL;
    }
    user_pd_in_use = 1;
    return make_identity_pd(user_pd, user_ft, 0x7);
}

void paging_release_user_pd(uint32_t* pd) {
    if (pd == user_pd) {
        memset(user_pd, 0, sizeof(user_pd));
        memset(user_ft, 0, sizeof(user_ft));
        user_pd_in_use = 0;
    }
}

void paging_mark_user(uint32_t* pd, uint32_t start, uint32_t size) {
    if (!pd || size == 0) {
        return;
    }

    uint32_t* ft = (uint32_t*)(pd[0] & ~0xFFF);
    if (!ft) {
        return;
    }

    pd[0] |= 0x4;
    uint32_t s = start >> 12;
    uint32_t end = start + size;
    if (end < start) {
        end = 0xFFFFFFFF;
    }
    uint32_t e = (end + 0xFFF) >> 12;

    for (uint32_t i = s; i < e && i < 1024; i++) {
        ft[i] |= 0x4;
    }
}

void paging_switch(uint32_t* pd) {
    if (!pd) {
        return;
    }
    __asm__ volatile("mov %0, %%cr3" : : "r"(pd));
}

uint32_t* paging_get_kernel_pd() {
    return page_directory;
}

int paging_is_enabled() {
    uint32_t cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    return (cr0 & 0x80000000) ? 1 : 0;
}

int paging_is_initialized() {
    return paging_ready;
}
