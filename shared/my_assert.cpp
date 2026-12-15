#include <stdio.h>   // printf and snprintf
#include <stdlib.h>  // abort
#include <unistd.h>  // getpid
#include <stdarg.h>
#include "notify.h"
#include "lang.h"
#include "macro.h"
#include "my_assert.h"
#include "proc.h"

constexpr size_t msg_buf = 2048 + 1;

__BEGIN_DECLS
_Noreturn void my_assert_(const assert_info* pInfo, const char* extra_msg)
{
    struct buf
    {
        char program[PROC_BUFF_N];
        char msg[(msg_buf * 2) + sizeof(program)];  // yes, actually need cpp mode for this. nyaa. just to avoid inline memset.
    } buf = {};

    sys_thr_get_name(getpid(), buf.program);
    snprintf(buf.msg, _countof_1(buf.msg), "Assertion failed: (%s), program %s, function %s, file %s, line %ld.%s", pInfo->failedexpr, buf.program, pInfo->func, pInfo->file, pInfo->line, extra_msg ? extra_msg : "");
    printf("%s\n", buf.msg);
    notify_(NOTIFY_DEBUG_DISPLAY, pInfo->user, "%s", buf.msg);
    notify_release(L10N("Error interno, el payload se ha detenido.", "Internal error, the payload has stopped."));
    abort();
}

_Noreturn void my_assertf_(const assert_info* pInfo, const char* fmt, ...)
{
    char buf[msg_buf] = {};
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, _countof_1(buf), fmt, args);
    va_end(args);
    my_assert_(pInfo, buf);
}
__END_DECLS
