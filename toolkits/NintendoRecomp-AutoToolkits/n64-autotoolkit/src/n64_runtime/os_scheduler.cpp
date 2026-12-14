#include "n64_runtime/os_scheduler.hpp"
#include "n64_runtime/runtime_core.hpp"
#include <format>

namespace n64_rt {

void OsScheduler::register_thread(uint32_t thread_vaddr, uint32_t entry_vaddr, uint32_t arg_a0, uint32_t stack_top, int32_t prio) {
    for (auto& t : threads_) {
        if (t.os_thread_vaddr == thread_vaddr) {
            t.entry_vaddr = entry_vaddr; t.arg_a0 = arg_a0; t.stack_top = stack_top; t.priority = prio;
            return;
        }
    }
    threads_.push_back(ManagedThread{thread_vaddr, entry_vaddr, arg_a0, stack_top, prio, false, false});
}

void OsScheduler::start_thread(uint32_t thread_vaddr) {
    for (auto& t : threads_) if (t.os_thread_vaddr == thread_vaddr) t.started = true;
}

void OsScheduler::set_event_mesg(uint32_t event_id, uint32_t mq_vaddr, uint32_t msg) {
    if (event_id == 10) { vi_mq_vaddr_ = mq_vaddr; vi_msg_ = msg; }
    else if (event_id == 8) { pi_mq_vaddr_ = mq_vaddr; pi_msg_ = msg; }
}

void OsScheduler::dispatch_next(RuntimeEnvironment& rt, CpuContext& ctx) {
    if (++dispatch_cycles_ > 32) return;

    while (true) {
        // Check RDRAM state (+0x10) of any registered OSThread to see if native osStartThread marked it RUNNABLE (2)
        for (auto& t : threads_) {
            if (!t.started && ctx.rdram) {
                uint32_t phys = (t.os_thread_vaddr + 0x10) & 0x1FFFFFFFu;
                if (phys + 2 <= 0x800000u) {
                    uint16_t st = (uint16_t(ctx.rdram[phys]) << 8) | uint16_t(ctx.rdram[phys + 1]);
                    if (st == 2) t.started = true;
                }
            }
        }
        // Check RDRAM state (+0x10) of any registered OSThread to see if native osStartThread marked it RUNNABLE (2)
        for (auto& t : threads_) {
            if (!t.started && ctx.rdram) {
                uint32_t phys = (t.os_thread_vaddr + 0x10) & 0x1FFFFFFFu;
                if (phys + 2 <= 0x800000u) {
                    uint16_t st = (uint16_t(ctx.rdram[phys]) << 8) | uint16_t(ctx.rdram[phys + 1]);
                    if (st == 2) t.started = true;
                }
            }
        }
        ManagedThread* best = nullptr;
        for (auto& t : threads_) {
            if (t.started && !t.finished && t.entry_vaddr != 0) {
                if (!best || t.priority > best->priority) best = &t;
            }
        }
        if (!best) break;

        best->finished = true;
        rt.log_trace(std::format("[SCHED_RUN] Launching thread {:#010x} -> entry {:#010x} (prio {})",
                                 best->os_thread_vaddr, best->entry_vaddr, best->priority));
        CpuContext thread_ctx = ctx;
        thread_ctx.r[4] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(best->arg_a0)));
        if (best->stack_top != 0) {
            thread_ctx.r[29] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(best->stack_top)));
        }
        rt.call_vaddr(thread_ctx, best->entry_vaddr);
    }
}

} // namespace n64_rt


