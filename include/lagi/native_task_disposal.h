#pragma once
struct s_task;
namespace lagi::tasks {
// Host-only ownership: Azel work areas have virtual callbacks but no virtual
// destructor. Opt in only when the creator knows the concrete C++ type.
using WorkAreaDisposer=void(*)(void*);
void register_work_area_disposer(void* area,WorkAreaDisposer disposer);
// Borrowed address lookup only; null if the task is no longer linked.
s_task* find_linked_work_area_task(const void* area);
}
