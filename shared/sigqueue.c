/* Copyright (C) 2026 John Törnblom

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING. If not, see
<http://www.gnu.org/licenses/>.  */

/* Modified in 2026 for ps5-force-120hz: preserve errno in on_signal, serialize
   concurrent signal producers across threads with sa_mask + atomic_flag, set
   O_NONBLOCK and FD_CLOEXEC on both pipe ends, avoid looping on EAGAIN in the
   signal handler, and treat EAGAIN on pipe drain as non-fatal. */

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdatomic.h>
#include <string.h>
#include <unistd.h>

#include "sigqueue.h"

/**
 * Size of the signal queue.
 **/
#define SIG_QUEUE_SIZE 0x1000

/**
 * Use the self-pipe trick with a ring buffer to process signals.
 **/
static siginfo_t sig_queue[SIG_QUEUE_SIZE] = {};
static atomic_int sig_head = 0;
static atomic_int sig_tail = 0;
static atomic_flag sig_lock = ATOMIC_FLAG_INIT;
static int sig_pipe[2] = {-1, -1};

/**
 * Signal handler. sa_mask blocks all signals while this runs so a single thread
 * cannot re-enter it and deadlock on sig_lock; sig_lock protects against two
 * different threads handling signals concurrently.
 **/
static void on_signal(int sn, siginfo_t* si, void* ctx)
{
    const int saved_errno = errno;
    (void)sn;
    (void)ctx;

    while (atomic_flag_test_and_set_explicit(&sig_lock, memory_order_acquire))
    {
    }
    int head = atomic_load_explicit(&sig_head, memory_order_relaxed);
    int tail = atomic_load_explicit(&sig_tail, memory_order_acquire);
    int next = (head + 1) % SIG_QUEUE_SIZE;

    if (next != tail)
    {
        sig_queue[head] = *si;
        atomic_store_explicit(&sig_head, next, memory_order_release);
    }
    atomic_flag_clear_explicit(&sig_lock, memory_order_release);

    // The pipe is only a wakeup cue: if it is already full (EAGAIN), do not
    // block or spin inside the signal handler.
    const int wfd = sig_pipe[1];
    if (wfd >= 0)
    {
        ssize_t wr;
        do
        {
            wr = write(wfd, "x", 1);
        } while (wr < 0 && errno == EINTR);
    }

    errno = saved_errno;
}

int sigqueue_init(void)
{
    if (pipe(sig_pipe) != 0)
    {
        sig_pipe[0] = -1;
        sig_pipe[1] = -1;
        return -1;
    }

    for (int i = 0; i < 2; i++)
    {
        const int fd_flags = fcntl(sig_pipe[i], F_GETFD, 0);
        const int fl_flags = fcntl(sig_pipe[i], F_GETFL, 0);
        if (fd_flags < 0 || fl_flags < 0 ||
            fcntl(sig_pipe[i], F_SETFD, fd_flags | FD_CLOEXEC) < 0 ||
            fcntl(sig_pipe[i], F_SETFL, fl_flags | O_NONBLOCK) < 0)
        {
            const int err = errno;
            sigqueue_fini();
            errno = err;
            return -1;
        }
    }

    return 0;
}

void sigqueue_fini(void)
{
    if (sig_pipe[0] >= 0)
    {
        close(sig_pipe[0]);
        sig_pipe[0] = -1;
    }
    if (sig_pipe[1] >= 0)
    {
        close(sig_pipe[1]);
        sig_pipe[1] = -1;
    }
}

int sigqueue_subscribe(int sig)
{
    struct sigaction sa = {
        .sa_sigaction = on_signal,
        .sa_flags = SA_SIGINFO | SA_RESTART};

    sigfillset(&sa.sa_mask);

    return sigaction(sig, &sa, 0);
}

int sigqueue_consume(sigqueue_cb_t* cb, int timeout_ms)
{
    if (sig_pipe[0] < 0)
    {
        errno = EBADF;
        return -1;
    }

    char buf[SIG_QUEUE_SIZE];
    struct pollfd pfd = {
        .fd = sig_pipe[0],
        .events = POLLIN};
    siginfo_t si;

    // Drain immediately without blocking if signals are already queued.
    if (atomic_load_explicit(&sig_tail, memory_order_relaxed) == atomic_load_explicit(&sig_head, memory_order_acquire))
    {
        const int pr = poll(&pfd, 1, timeout_ms);
        if (pr == -1)
        {
            if (errno != EINTR)
            {
                return -1;
            }
        }
    }
    else
    {
        pfd.revents = POLLIN;
    }

    if (pfd.revents & POLLIN)
    {
        for (;;)
        {
            const ssize_t rr = read(sig_pipe[0], buf, sizeof(buf));
            if (rr > 0)
            {
                if ((size_t)rr < sizeof(buf))
                {
                    break;
                }
                continue;
            }
            if (rr == 0)
            {
                break;
            }
            if (errno == EINTR)
            {
                continue;
            }
            if (errno == EAGAIN)
            {
                break;
            }
            return -1;
        }
    }

    int n = 0;
    while (atomic_load_explicit(&sig_tail, memory_order_relaxed) != atomic_load_explicit(&sig_head, memory_order_acquire))
    {
        const int tail = atomic_load_explicit(&sig_tail, memory_order_relaxed);
        memcpy(&si, &sig_queue[tail], sizeof(si));
        atomic_store_explicit(&sig_tail, (tail + 1) % SIG_QUEUE_SIZE, memory_order_release);
        cb(&si);
        n++;
    }

    return n;
}
