#include "patch_reg.hpp"
#include "../shared/proc.h"

void PatchRegistry::remove_stale_pids_locked()
{
    for (auto it = patched.begin(); it != patched.end();)
    {
        if (proc_gone(it->first))
        {
            printf("Removing stale pid %d\n", it->first);
            it = patched.erase(it);
        }
        else
        {
            it++;
        }
    }
}

bool PatchRegistry::is_patched(const pid_t pid, const uint32_t module_handle, const uint32_t path_hash)
{
    std::lock_guard<std::mutex> lock(mtx);
    auto it = patched.find(pid);
    if (it == patched.end())
    {
        return false;
    }
    auto it2 = it->second.find(path_hash);
    if (it2 == it->second.end())
    {
        return false;
    }
    return it2->second == module_handle;
}

void PatchRegistry::mark_patched(const pid_t pid, const uint32_t module_handle, const uint32_t path_hash)
{
    std::lock_guard<std::mutex> lock(mtx);
    patched[pid][path_hash] = module_handle;
}

uint32_t PatchRegistry::find_module(const pid_t pid, const uint32_t path_hash)
{
    std::lock_guard<std::mutex> lock(mtx);
    auto it = patched.find(pid);
    if (it == patched.end())
    {
        return 0;
    }
    auto it2 = it->second.find(path_hash);
    if (it2 == it->second.end())
    {
        return 0;
    }
    return it2->second;
}

bool PatchRegistry::clear_if_exists(const pid_t pid)
{
    std::lock_guard<std::mutex> lock(mtx);
    remove_stale_pids_locked();
    auto it = patched.find(pid);
    if (it == patched.end())
    {
        return false;
    }
    patched.erase(it);
    return true;
}
