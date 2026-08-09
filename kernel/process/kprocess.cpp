#include "services/service.h"
#include "kernel/types.h"
#include "kprocess.h"

#include <random>

namespace Auranx::Kernel::Process {
KProcess::KProcess(Kernel *kernel, const std::shared_ptr<Services::Service> &service) : KAutoObject(AutoType::KProcess, kernel),
    service_loop(std::bind_front(&Services::Service::RunServiceLoop, service, this)) {

    auto *main_thread=kernel->CreateThread(this);
    thread_list.push_back(main_thread);


    std::random_device random_device;
    std::mt19937_64 rng{random_device()};
    std::uniform_int_distribution<uint64_t> dist(0, 100000);

    for (size_t i=0; i<4; ++i)
        entropy_arr[i]=dist(rng);
}

KProcess::~KProcess() {
    for (auto * thread : thread_list) {
        kernel->DestroyObject(thread);
    }
}

void KProcess::Kill() {
    for (auto * thread : thread_list) {
        thread->Stop();
    }
    this_p_state=ProcessState::ProcessEvent_Exited;
}

void * KProcess::MapMemory(void *dest_addr, void *src_addr, uint64_t size) {
    const auto &region_type_info=kernel->memory_manager.regions[Memory::MemoryRegionType::Code];
    dest_addr=region_type_info.base+reinterpret_cast<uint64_t>(dest_addr);
    src_addr=reinterpret_cast<uint64_t>(src_addr)+static_cast<uint8_t*>(kernel->memory_manager.base.first);

    kernel->memory_manager.MapMemory(Memory::KMemoryBlockInfo{
        .base = reinterpret_cast<uint64_t>(dest_addr),
        .size = size,
        .state = Memory::MemoryType::Code
    });
    allocations.emplace_back(src_addr, dest_addr, size);

    // testing memory mirrors, it's working by now
    *static_cast<uint64_t*>(dest_addr)=entropy_arr[0];
    if (*static_cast<uint64_t*>(src_addr)!=entropy_arr[0]) {

    }

    return dest_addr;
}

void KProcess::UnmapMemory(void *dest_addr, const void *src_addr, const uint64_t size) {
    for (auto alloc_it=allocations.begin(); alloc_it!=allocations.end(); ) {
        if (std::get<0>(*alloc_it) !=src_addr) {
            ++alloc_it;
            continue;
        }
        const auto dest_size=std::get<2>(*alloc_it);
        if (dest_size !=size) {
        }
        const auto &region_type_info=kernel->memory_manager.regions[Memory::MemoryRegionType::Code];

        auto *dest_code_addr=region_type_info.base+reinterpret_cast<uint64_t>(dest_addr);
        kernel->memory_manager.UnmapMemory(Memory::KMemoryBlockInfo{
            .base = reinterpret_cast<uint64_t>(dest_code_addr),.size = dest_size}
            );

        allocations.erase(alloc_it);
        return;
    }
}

void KProcess::SetMemoryPermission(void *addr, uint64_t size, uint32_t permission) {
    //TODO
}

void KProcess::Start() {
    if (!service_loop && thread_list.empty()) {
        thread_list.emplace_back(kernel->CreateThread(this));
    }
    for (auto *thread : thread_list) {
        kernel->scheduler->Preempt(thread);
    }
    this_p_state=ProcessState::ProcessEvent_Running;
}
}
