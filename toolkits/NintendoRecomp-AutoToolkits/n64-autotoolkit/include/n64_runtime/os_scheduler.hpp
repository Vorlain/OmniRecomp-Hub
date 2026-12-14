#pragma once

#include <cstdint>
#include <vector>

namespace n64_rt {

class RuntimeEnvironment;
struct CpuContext;

struct ManagedThread {
    uint32_t os_thread_vaddr = 0;
    uint32_t entry_vaddr = 0;
    uint32_t arg_a0 = 0;
    uint32_t stack_top = 0;
    int32_t priority = 0;
    bool started = false;
    bool finished = false;
};

class OsScheduler {
public:
    void register_thread(uint32_t thread_vaddr, uint32_t entry_vaddr, uint32_t arg_a0, uint32_t stack_top, int32_t prio);
    void start_thread(uint32_t thread_vaddr);
    void set_event_mesg(uint32_t event_id, uint32_t mq_vaddr, uint32_t msg);

    // Dispatches highest-priority runnable thread and pumps VI/PI events
    void dispatch_next(RuntimeEnvironment& rt, CpuContext& ctx);

    [[nodiscard]] const std::vector<ManagedThread>& threads() const noexcept { return threads_; }

private:
    std::vector<ManagedThread> threads_;
    uint32_t vi_mq_vaddr_ = 0;
    uint32_t vi_msg_ = 0;
    uint32_t pi_mq_vaddr_ = 0;
    uint32_t pi_msg_ = 0;
    int dispatch_cycles_ = 0;
};

} // namespace n64_rt
