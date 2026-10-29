#ifndef PROCESS_H
#define PROCESS_H

#include <unistd.h>

namespace bukreev
{
    struct Process
    {
        pid_t pid;
        int rd, wr;
    };

    Process spawnProcess(size_t seed);
}

#endif
