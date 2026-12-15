#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/syscall.h>

#include "macro.h"
#include "notify.h"
#include "proc.h"

int sys_thr_get_name(const int pid, char buf[PROC_BUFF_N])
{
    const int SYS_thr_get_name = 0x268;
    // note: cant use sizeof(buf), compiler will tell you sizeof(char*)!
    return syscall(SYS_thr_get_name, pid, buf, PROC_BUFF_N);
}

static int proc_sysctl_foreach(int mib[4], proc_iter_cb_t cb, void* ctx)
{
    for (int attempt = 0; attempt < 3; attempt++)
    {
        size_t buf_size = 0;
        if (sysctl(mib, 4, 0, &buf_size, 0, 0) != 0)
        {
            return -1;
        }
        if (buf_size == 0)
        {
            errno = EIO;
            return -1;
        }
        const size_t alloc_size = buf_size * 2;
        if (alloc_size < buf_size)
        {
            errno = ENOMEM;
            return -1;
        }
        uint8_t* buf = (uint8_t*)malloc(alloc_size);
        if (!buf)
        {
            return -1;
        }
        buf_size = alloc_size;
        if (sysctl(mib, 4, buf, &buf_size, 0, 0) != 0)
        {
            const int err = errno;
            free(buf);
            if (err == ENOMEM)
            {
                continue;
            }
            errno = err;
            return -1;
        }
        const uint8_t* const end = buf + buf_size;
        for (const uint8_t* ptr = buf; ptr < end;)
        {
            if ((size_t)(end - ptr) < sizeof(struct kinfo_proc))
            {
                free(buf);
                errno = EIO;
                return -1;
            }
            const struct kinfo_proc* ki = (const struct kinfo_proc*)ptr;
            if (ki->ki_structsize <= 0 || (size_t)ki->ki_structsize > (size_t)(end - ptr))
            {
                free(buf);
                errno = EIO;
                return -1;
            }
            if (!cb(ki, ctx))
            {
                break;
            }
            ptr += ki->ki_structsize;
        }
        free(buf);
        return 0;
    }
    errno = ENOMEM;
    return -1;
}

int proc_foreach(proc_iter_cb_t cb, void* ctx)
{
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
    return proc_sysctl_foreach(mib, cb, ctx);
}

int proc_foreach_thread(const pid_t pid, proc_iter_cb_t cb, void* ctx)
{
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID | KERN_PROC_INC_THREAD, pid};
    return proc_sysctl_foreach(mib, cb, ctx);
}

struct thread_mark_ctx
{
    const char* mark1;
    const char* mark2;
    bool matched;
};

static bool check_thread_mark_cb(const struct kinfo_proc* ki, void* arg)
{
    struct thread_mark_ctx* c = (struct thread_mark_ctx*)arg;
    if ((c->mark1 && strncmp(ki->ki_tdname, c->mark1, sizeof(ki->ki_tdname)) == 0) ||
        (c->mark2 && strncmp(ki->ki_tdname, c->mark2, sizeof(ki->ki_tdname)) == 0))
    {
        c->matched = true;
        return false;
    }
    return true;
}

int proc_has_thread_mark(const pid_t pid, const char* mark1, const char* mark2)
{
    struct thread_mark_ctx c = {.mark1 = mark1, .mark2 = mark2, .matched = false};
    if (proc_foreach_thread(pid, check_thread_mark_cb, &c) != 0)
    {
        return -1;
    }
    return c.matched ? 1 : 0;
}

struct findpid_ctx
{
    const char* procname;
    pid_t mypid;
    pid_t pid;
};

static bool findpid_cb(const struct kinfo_proc* ki, void* arg)
{
    struct findpid_ctx* c = (struct findpid_ctx*)arg;
    if (ki->ki_pid != c->mypid &&
        strncmp(ki->ki_comm, c->procname, sizeof(ki->ki_comm)) == 0 &&
        (c->pid == -1 || ki->ki_pid < c->pid))
    {
        c->pid = ki->ki_pid;
    }
    return true;
}

pid_t findpid(const char* procname)
{
    struct findpid_ctx c = {.procname = procname, .mypid = getpid(), .pid = -1};
    if (proc_foreach(findpid_cb, &c) != 0)
    {
        if (errno == ESRCH)
        {
            errno = EIO;
        }
        return -2;
    }
    if (c.pid == -1)
    {
        errno = ESRCH;
    }
    return c.pid;
}

#if !defined(SSTOP)
#define SSTOP 4  // sys/proc.h, process debugging or suspension
#endif
// sys/proc.h p_flag bits, same on PS4 and PS5 kernels
#define PROC_P_TRACED 0x00800
#define PROC_P_WEXIT 0x02000
#define PROC_P_STOPPED_SIG 0x20000

struct stopped_ctx
{
    pid_t pid;
    int result;
};

static bool proc_is_stopped_cb(const struct kinfo_proc* ki, void* arg)
{
    struct stopped_ctx* c = (struct stopped_ctx*)arg;
    // SSTOP is also reported while a process exits (P_STOPPED_SINGLE)
    // or sits in a debugger, count only a SIGSTOP of a live, untraced process
    c->result = ki->ki_pid == c->pid && ki->ki_stat == SSTOP && (ki->ki_flag & PROC_P_STOPPED_SIG) &&
                !(ki->ki_flag & (PROC_P_WEXIT | PROC_P_TRACED));
    return false;
}

int proc_is_stopped(const pid_t pid)
{
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID, pid};
    struct stopped_ctx c = {.pid = pid, .result = -1};
    if (proc_sysctl_foreach(mib, proc_is_stopped_cb, &c) != 0)
    {
        return -1;
    }
    return c.result;
}

bool proc_gone(const pid_t pid)
{
    return kill(pid, 0) != 0 && errno == ESRCH;
}

/**
 * True once pid is gone, false if it still exists after max_ms.
 **/
static bool wait_pid_gone(const pid_t pid, const int max_ms)
{
    for (int waited = 0; !proc_gone(pid); waited += 100)
    {
        if (waited >= max_ms)
        {
            return false;
        }
        usleep(100 * 1000);
    }
    return true;
}

static bool stop_pid_gracefully(const pid_t pid, const char* procname)
{
    // v1.6.3: SIGTERM first, so a patch-server.elf finishes the patch in progress and exits clean
    if (kill(pid, SIGTERM) != 0)
    {
        if (errno == ESRCH)
        {
            return true;
        }
        ui_perror("kill", "not enough permissions?");
        return false;
    }
    printf("SIGTERM %d for %s\n", pid, procname);
    if (wait_pid_gone(pid, KILL_TERM_WAIT_MS))
    {
        return true;
    }
    if (kill(pid, SIGKILL) != 0)
    {
        if (errno == ESRCH)
        {
            return true;
        }
        ui_perror("kill", "not enough permissions?");
        return false;
    }
    printf("%s pid %d still running after SIGTERM, killed\n", procname, pid);
    if (!wait_pid_gone(pid, 10 * 1000))
    {
        printf("gave up waiting for pid %d to exit\n", pid);
        return false;
    }
    return true;
}

struct kill_list_ctx
{
    const char* procname;
    pid_t mypid;
    pid_t pids[64];
    size_t count;
    bool overflow;
};

static bool collect_pids_cb(const struct kinfo_proc* ki, void* arg)
{
    struct kill_list_ctx* c = (struct kill_list_ctx*)arg;
    if (ki->ki_pid != c->mypid &&
        strncmp(ki->ki_comm, c->procname, sizeof(ki->ki_comm)) == 0)
    {
        if (c->count < _countof(c->pids))
        {
            c->pids[c->count++] = ki->ki_pid;
        }
        else
        {
            c->overflow = true;
        }
    }
    return true;
}

void kill_last_pid(const char* procname)
{
    struct kill_list_ctx c = {.procname = procname, .mypid = getpid(), .count = 0, .overflow = false};
    if (proc_foreach(collect_pids_cb, &c) != 0)
    {
        return;
    }
    for (size_t i = 0; i < c.count; i++)
    {
        stop_pid_gracefully(c.pids[i], procname);
    }
}

bool kill_last_marked_pid(const char* procname, const char* mark1, const char* mark2)
{
    struct kill_list_ctx c = {.procname = procname, .mypid = getpid(), .count = 0, .overflow = false};
    if (proc_foreach(collect_pids_cb, &c) != 0)
    {
        return false;
    }
    bool all_ours = !c.overflow;
    for (size_t i = 0; i < c.count; i++)
    {
        const pid_t pid = c.pids[i];
        const int mark = proc_has_thread_mark(pid, mark1, mark2);
        if (mark == 1)
        {
            if (!stop_pid_gracefully(pid, procname))
            {
                all_ours = false;
            }
        }
        else if (mark == 0 || !proc_gone(pid))
        {
            all_ours = false;
        }
    }
    return all_ours;
}
