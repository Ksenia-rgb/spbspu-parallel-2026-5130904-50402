#include "process.hpp"
#include <stdexcept>

bukreev::Process bukreev::spawnProcess(size_t seed)
{
    int input[2];
    int output[2];

    if (pipe(input) < 0)
    {
        throw std::runtime_error("input pipe");
    }

    if (pipe(output) < 0)
    {
        close(input[0]);
        close(input[1]);
        throw std::runtime_error("output pipe");
    }

    const pid_t pid = fork();
    if (pid < 0)
    {
        close(input[0]);
        close(input[1]);
        close(output[0]);
        close(output[1]);
        throw std::runtime_error("fork");
    }

    if (pid == 0)
    {
        close(input[1]);
        close(output[0]);
        _exit(0);
    }

    close(input[0]);
    close(output[1]);

    Process p;
    p.pid = pid;
    p.rd = output[0];
    p.wr = input[1];

    return p;
}
