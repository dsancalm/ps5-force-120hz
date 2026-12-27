// PC tests for shared/sigqueue.c on Linux (self-pipe + siginfo_t ring buffer).

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

#include <vector>

#include "../shared/sigqueue.h"

static int failures = 0;

#define EXPECT(cond, why)                                                 \
    do                                                                    \
    {                                                                     \
        if (!(cond))                                                      \
        {                                                                 \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, why); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

struct received_sig
{
    int signo;
    int val;
};

static std::vector<received_sig> g_received;

static void on_sig(const siginfo_t* si)
{
    g_received.push_back({si->si_signo, si->si_value.sival_int});
}

int main(void)
{
    errno = 0;
    EXPECT(sigqueue_consume(on_sig, 0) == -1 && errno == EBADF,
           "consume before init fails with EBADF");

    // calling fini before init is safe and does nothing
    sigqueue_fini();

    EXPECT(sigqueue_init() == 0, "sigqueue_init succeeds");
    EXPECT(sigqueue_consume(on_sig, 5) == 0 && g_received.empty(),
           "consume with empty queue times out cleanly");

    EXPECT(sigqueue_subscribe(0) == -1, "subscribe rejects signal 0");
    EXPECT(sigqueue_subscribe(SIGKILL) == -1, "subscribe rejects SIGKILL");
    EXPECT(sigqueue_subscribe(SIGUSR1) == 0, "subscribe SIGUSR1 succeeds");

    // errno is preserved across handler invocation
    errno = EPROTO;
    EXPECT(raise(SIGUSR1) == 0, "raise SIGUSR1 succeeds");
    EXPECT(errno == EPROTO, "on_signal preserves errno");
    EXPECT(sigqueue_consume(on_sig, 100) == 1 && g_received.size() == 1 &&
               g_received[0].signo == SIGUSR1,
           "raised SIGUSR1 is delivered");
    g_received.clear();

    // real-time signals carry distinct payloads in FIFO order without coalescing
    const int rtsig = SIGRTMIN;
    EXPECT(sigqueue_subscribe(rtsig) == 0, "subscribe SIGRTMIN succeeds");
    for (int i = 10; i < 15; i++)
    {
        union sigval sv = {};
        sv.sival_int = i;
        EXPECT(sigqueue(getpid(), rtsig, sv) == 0, "sigqueue rtsig succeeds");
    }
    const int n = sigqueue_consume(on_sig, 100);
    EXPECT(n == 5 && g_received.size() == 5, "all 5 queued signals delivered");
    if (g_received.size() == 5)
    {
        for (int i = 0; i < 5; i++)
        {
            EXPECT(g_received[i].signo == rtsig && g_received[i].val == 10 + i,
                   "signal payload matches FIFO order");
        }
    }
    g_received.clear();

    // fini and double-fini are safe, and consume after fini returns EBADF
    sigqueue_fini();
    sigqueue_fini();
    errno = 0;
    EXPECT(sigqueue_consume(on_sig, 0) == -1 && errno == EBADF,
           "consume after fini fails with EBADF");

    // init works again after fini
    EXPECT(sigqueue_init() == 0, "re-init succeeds");
    union sigval sv = {};
    sv.sival_int = 99;
    EXPECT(sigqueue(getpid(), rtsig, sv) == 0, "sigqueue after re-init succeeds");
    EXPECT(sigqueue_consume(on_sig, 100) == 1 && g_received.size() == 1 &&
               g_received[0].val == 99,
           "signal delivered after re-init");
    sigqueue_fini();

    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("sigqueue tests passed");
    return 0;
}
