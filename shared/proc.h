#pragma once

#include <stdbool.h>
#include <sys/cdefs.h>
#include <unistd.h>

#define PROC_BUFF_N 32

struct kinfo_proc;

__BEGIN_DECLS
/**
 * Callback for proc_foreach / proc_foreach_thread. It returns false to stop early.
 **/
typedef bool (*proc_iter_cb_t)(const struct kinfo_proc* ki, void* ctx);
/**
 * Iterates over all processes (KERN_PROC_PROC). It validates the buffer bounds and
 * ki_structsize, and retries on ENOMEM. Returns 0 on success (including an early
 * stop) or -1 on error (with errno set).
 **/
int proc_foreach(proc_iter_cb_t cb, void* ctx);
/**
 * Iterates over all threads of pid (KERN_PROC_PID | KERN_PROC_INC_THREAD).
 * Returns 0 on success (including an early stop) or -1 on error (with errno set).
 **/
int proc_foreach_thread(const pid_t pid, proc_iter_cb_t cb, void* ctx);
/**
 * Returns 1 if pid has a thread named mark1 (or mark2, if non-NULL), 0 if none
 * match, or -1 if the thread list could not be read (with errno set).
 **/
int proc_has_thread_mark(const pid_t pid, const char* mark1, const char* mark2);
/**
 * Gets the thread name of the given pid. The maximum size of buf is 32 bytes: in a
 * larger one the name is still truncated to 31 characters plus the null terminator.
 **/
int sys_thr_get_name(const int pid, char buf[PROC_BUFF_N]);
/**
 * Finds the pid of a process with the given name (excluding the caller). If
 * several processes share the name, the lowest pid is returned.
 * Returns -1 (errno == ESRCH) when no such process exists, or <= -2 on error.
 **/
pid_t findpid(const char* procname);
// v1.6.3: time that the stop helpers wait between SIGTERM and SIGKILL
#define KILL_TERM_WAIT_MS (5 * 1000)
/**
 * Ends every other process named procname that has a thread named mark1 (or
 * mark2). Those without the mark, or that can't be read, are left untouched. Returns
 * true if the listing succeeded and no foreign/unreadable procname was left running.
 **/
bool kill_last_marked_pid(const char* procname, const char* mark1, const char* mark2);
/**
 * Returns 1 if the process is stopped by a signal (SIGSTOP), 0 if it is not
 * (running, exiting, traced), or -1 if it does not exist or its state can't be read.
 **/
int proc_is_stopped(const pid_t pid);
/**
 * Returns true only if the process no longer exists (kill(pid, 0) fails with ESRCH).
 * It tells an exited process from one whose state can't be read.
 **/
bool proc_gone(const pid_t pid);
__END_DECLS
