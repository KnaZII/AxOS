#ifndef SMOKE_H
#define SMOKE_H

#include "kernel.h"
#include "fat.h"
#include "vfs.h"

int smoke_run_runtime(FatFs* fat, Vfs* vfs, int include_fs_checks);

#endif
