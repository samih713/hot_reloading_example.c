#include "hot_reload.h"

void recompile(const char *compile)
{
#if defined(DEBUG)
    static const char *msg = "Recompiling so...\n";
    write(1, msg, strlen(msg));
#endif // DEBUG
    system(compile);
}