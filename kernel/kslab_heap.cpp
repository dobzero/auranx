#include "kslab_heap.h"
namespace Auranx::Kernel {
SlabHeapInfo::SlabHeapInfo(void *slab_start, void *slab_end, const uint64_t size_unique) : start(slab_start), end(slab_end), objsize(size_unique), next(slab_start),
    freelist(std::make_unique<FlatList<KAutoObject*, 90>>()) {

}

void * SlabHeapInfo::NextObject() {
    if (auto &list=freelist->list; !list.empty()) {
        auto *obj = list.front();
        list.pop_front();
        return obj;
    }
    if (end==next) {

    }
    auto *object=next;
    next=static_cast<uint8_t *>(next)+objsize;
    return object;
}

void SlabHeapInfo::FreeObject(void *obj) {
    if (auto *last=static_cast<uint8_t *>(next)-objsize; last==obj) {
        next=last;
        return;
    }
    auto &list=freelist->list;
    list.push_back(static_cast<KAutoObject *>(obj));
}

std::array<uint8_t, sizeof(Process::KProcess)*2> process_buffer;
std::array<uint8_t, sizeof(Process::KThread)*30> thread_buffer;
std::array<uint8_t, sizeof(Hipc::KPort)*2> port_buffer;
KObjectAllocator::KObjectAllocator() {
#if 1

    auto allocate=std::make_tuple(std::make_pair(&kprocess_slab, &process_buffer), std::make_pair(&kthread_slab, &thread_buffer), std::make_pair(&kport_slab, &port_buffer));

    std::apply([&](auto&& ...allocate_pair) {
        auto emplace_this=[&](auto &emplace_slab) {
            CreateSlabOf(*emplace_slab.first, *emplace_slab.second);
        };
        (emplace_this(allocate_pair), ...);
    }, allocate);
#else
    kprocess_slab.emplace(CreateSlabOf<Process::KProcess>(process_buffer.data(), 2));
    kthread_slab.emplace(CreateSlabOf<Process::KThread>(thread_buffer.data(), 3));
    kport_slab.emplace(CreateSlabOf<Hipc::KPort>(port_buffer.data(), 1));
#endif
}

}
