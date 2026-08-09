#pragma once
#include <memory>
#include "memory/k_memory_manager.h"
#include "process/kprocess.h"
#include "kslab_heap.h"
#include "../types.h"

namespace Auranx::Services {
class Service;
}

namespace Auranx::Kernel {
using Service=std::shared_ptr<Services::Service>;
using Port=Hipc::KPort*;

struct KManagedPort {
    [[maybe_unused]] std::array<char, 12> portname;
    [[maybe_unused]] Hipc::KClientPort *client_port;
};
class Kernel {
public:
    Kernel();
    ~Kernel();

    Process::KProcess * GetCurrentProcess() const;
    Process::KProcess * CreateProcess(const Service &service);
    Process::KThread * CreateThread(Process::KProcess *parent);

    template<typename T>
    void DestroyObject(T * type) {
        object_allocator.Deallocate(type);
    }

    std::int32_t test={};
    std::list<KManagedPort> ports;
    FlatList<std::pair<Service, Port>, 2> port_list;


    std::unordered_map<uint32_t, Process::KProcess *> process_list;
    KObjectAllocator object_allocator;
    std::atomic<uint32_t> pid, tid;

    std::unique_ptr<KScheduler> scheduler;
    Memory::KMemoryManager memory_manager;
};

std::shared_ptr<Kernel> GetKernel();
void SetKernel(const std::shared_ptr<Kernel> &kernel);
}
