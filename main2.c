#include "hot_reload.h"

int main()
{
    const char *watch_files[] = {
        "add.c",
        NULL};
    const char *rc_command = "cc -c -fPIC add.c && cc add.o -shared -o libdyn.so";
    // main program loop
    while (true)
    {
        printf("loop....\n");
        if (monitor_file_changes(watch_files, IN_CLOSE_WRITE))
        {
            recompile(rc_command);
        }
        sleep(1);
    }
}

