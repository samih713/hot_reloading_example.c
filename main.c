#define _GNU_SOURCE

#include "main.h"
#include <stdio.h>
#include <unistd.h>
#include <dlfcn.h>
#include <stdlib.h>
#include <stdbool.h>

typedef int (*f_ptr)(int, int);
void recompile();

void *get_symbol(const char *shared_path, const char *sym)
{
    static void *handle;
    if (handle)
    {
        dlclose(handle);
        handle = NULL;
    }
    recompile();
    handle = dlmopen(LM_ID_NEWLM, shared_path, RTLD_NOW);
    if (!handle)
    {
        fprintf(stderr, "Error: %s\n", dlerror());
        exit(EXIT_FAILURE);
    }
    return dlsym(handle, sym);
}

int main()
{
    f_ptr add;
    while (true)
    {
        add = get_symbol("libdyn.so", "add");
        printf("%d\n", add(3, 4));
        printf("%d\n", sub(3, 4));
        sleep(1);
    }
    return 0;
}

void recompile()
{
    static const char *compile = "cc -c -fPIC add.c && cc -shared add.o -o libdyn.so";
    system(compile);
}