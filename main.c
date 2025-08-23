// Define _GNU_SOURCE before including dlfcn.h to enable access to dlmopen(),
// which is a GNU extension not available in POSIX
#define _GNU_SOURCE 

#include "main.h"
#include <stdio.h>
#include <unistd.h>
#include <dlfcn.h>
#include <stdlib.h>
#include <stdbool.h>

typedef int (*f_ptr)(int, int);

void *get_symbol(const char *shared_path, const char *sym)
{
    static void *handle;
    static const char *compile = "cc -c -fPIC add.c && cc -shared add.o -o libdyn.so";

    // Close any previously loaded shared object handle to avoid resource leaks.
    // When using dlmopen() with LM_ID_NEWLM, each call creates a new namespace,
    // so we don't strictly need to close the previous handle for reloading to work.
    // However, we close it to prevent accumulation of namespaces, as glibc supports
    // a maximum of 16 namespaces.
    if (handle) {
        dlclose(handle);
        handle = NULL;
    }

    system(compile);
    
    // This example demonstrates hot reloading of shared objects. The challenge arises
    // when the executable is linked against the shared object at compile time (as with
    // the 'sub' function below). This creates a runtime dependency, loading the shared
    // object into the application's default namespace at program startup.
    //
    // When a shared object is already loaded in the default namespace, dlopen() returns
    // a handle to the existing object rather than loading a fresh copy. This prevents
    // hot reloading because dlclose() only decrements the reference count - it won't
    // unload the object while the application still holds a reference to it.
    //
    // dlmopen() solves this by accepting an 'lmid' parameter that specifies the
    // link-map list (namespace) where the object should be loaded. Using LM_ID_NEWLM
    // creates a fresh namespace, allowing us to load an updated version of the shared
    // object independent of any version already loaded in the default namespace.
    //
    // Note: There could be a better solution by having 1-new name-space and reusing it
    // for loading reloaded shared objects.
    handle = dlmopen(LM_ID_NEWLM, shared_path, RTLD_NOW);
    if (!handle)
    {
        fprintf(stderr, "Error: %s\n", dlerror());
        exit(EXIT_FAILURE);
    }
    // Return a pointer to the requested symbol from the dynamically loaded shared object
    return dlsym(handle, sym);
}

int main()
{
    f_ptr add;
    // f_ptr sub;
    while (true)
    {
        add = get_symbol("libdyn.so", "add");
        // The 'sub' function is called directly by name, not through a dynamic handle.
        // This creates a compile-time linkage dependency, demonstrating the difference
        // between dynamically loaded symbols and statically linked symbols.
        // sub = get_symbol("libdyn.so", "sub");
        printf("%d\n", add(3, 4));
        printf("%d\n", sub(3, 4));
        sleep(1);
    }
    return 0;
}