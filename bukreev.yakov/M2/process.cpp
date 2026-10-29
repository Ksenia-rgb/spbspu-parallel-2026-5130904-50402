#include "process.hpp"
#include <stdexcept>

bukreev::Process bukreev::spawnProcess(size_t seed)
{
    const pid_t pid = fork();
    if (pid < 0)
    {
        throw std::runtime_error("fork");
    }

    if (pid == 0)
    {
        _exit(0);
    }

    return {pid};
}
