# Hot Reloading Shared Libraries in C (dlopen vs dlmopen)

This tiny example shows one way to "hot reload" code in a running C program by repeatedly rebuilding a shared object (`.so`) and loading the fresh copy at runtime.

## Files

- `add.c` – Defines two functions: `add` (hot‑reloaded) and `sub` (statically linked at program start).
- `main.h` – Declarations for `add` / `sub`.
- `main.c` – Runs an infinite loop, recompiles + reloads the shared object each iteration, and calls the updated `add` symbol via `dlmopen()`. It also calls `sub` directly (ordinary link‑time dependency) to contrast behaviors.
- `build.sh` – Builds the shared library (`libdyn.so`) and the executable (`dynamic`). The executable is linked against `libdyn.so`, so `sub` is resolved in the *initial* (base) namespace at startup.

## Core Idea

1. Build & start the program.
2. Program loop recompiles `add.c` into a new `libdyn.so` each second.
3. Each loop iteration calls `dlmopen(LM_ID_NEWLM, "libdyn.so", RTLD_NOW)` to load the freshly built library into a brand‑new namespace (link‑map list).
4. The function pointer for `add` is resolved with `dlsym()` from that newly loaded object and invoked.
5. Previous handle (if any) is closed with `dlclose()` to avoid leaking objects; this also helps stay within glibc's namespace limit (currently 16).

Because we use `LM_ID_NEWLM`, the dynamic loader does **not** return the already loaded instance—it creates a distinct copy in an isolated namespace, allowing changes in `add.c` to take effect without restarting the process.

`sub` is *not* looked up dynamically; it's referenced directly by name in `main.c`. That direct reference forces the linker to resolve `sub` at link / load time and keeps it in the base namespace. Rebuilding the library at runtime does **not** change the already‑bound `sub` symbol.

## dlopen() vs dlmopen()

| Aspect | `dlopen()` | `dlmopen()` |
|--------|------------|-------------|
| Namespace | Loads into caller's existing namespace | Can specify namespace (`LM_ID_BASE` or `LM_ID_NEWLM`) |
| Reload same path | Returns existing handle if already loaded in that namespace | `LM_ID_NEWLM` loads a fresh instance |
| Isolation | Symbols may collide / interpose within one namespace | Separate namespaces isolate symbol resolution |

We rely on `dlmopen(LM_ID_NEWLM, ...)` explicitly to force a fresh load each iteration.

## Trying It Out

```bash
./build.sh      # build executable + initial lib
./dynamic       # run (prints two numbers each second: add(3,4) and sub(3,4))
```
While it runs, edit `add.c`, e.g.:
```c
int add(int x, int y) { return (x + y) * 10; }
```
Save the file. Within a second the output from `add` changes (multiplied by 10). The `sub` output stays the same because it was bound at load time.

Stop the program with Ctrl+C.

## How Reloading Happens Each Loop

1. `system("cc -c -fPIC add.c && cc -shared add.o -o libdyn.so")` rebuilds the shared object.
2. `dlmopen(LM_ID_NEWLM, "libdyn.so", RTLD_NOW)` loads that new file into a *new* namespace.
3. `dlsym(handle, "add")` fetches the symbol address from that namespace instance.
4. Prior handle is closed (`dlclose`) to release resources.
5. Call the function pointer.

## Limitations / Caveats

- Creating a brand new namespace every reload can hit glibc's namespace limit (16) if you forget to `dlclose` or if dependencies pull in more objects.
- Statically linked references (like `sub`) will not update—only symbols resolved via `dlsym()` on newly loaded handles change.

## Possible Improvements

- Reuse a dedicated non‑base namespace instead of creating a new one every time (e.g., call `dlmopen` once, later use `dlopen` with a different path or versioned filename strategy).
- Add file change detection (inotify) instead of rebuilding unconditionally.

## Quick Reference

- `dlmopen(LM_ID_NEWLM, ...)` = load into a fresh namespace (enables multiple instances).
- `dlclose(handle)` = decrements ref count; when zero and unused, unloads object.
- `dlsym(handle, name)` = look up symbol in that handle's namespace.
- Base namespace includes: the main executable and any libraries linked at startup.
