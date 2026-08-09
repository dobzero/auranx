#pragma once
#include <optional>
#include <memory>
#include <mutex>

#include "process/kprocess.h"
#include "hipc/kport.h"
#include <types.h>

namespace Auranx::Kernel {
class SlabHeapInfo {
public:
    explicit SlabHeapInfo(void *slab_start, void *slab_end, uint64_t size_unique);
    void *NextObject();
    void FreeObject(void *obj);

private:
    void *start{};
    void *end{};
    uint64_t objsize{};
    void *next{};

    std::unique_ptr<FlatList<KAutoObject*, 90>> freelist;
};

template <typename T>
class KSlabHeap : public SlabHeapInfo {
public:
    KSlabHeap(void *start, const uint64_t count) : SlabHeapInfo(start, static_cast<uint8_t*>(start)+count*sizeof(T), sizeof(T)) {}
    template <typename ...Args>
    T * Allocate(Args && ... args) {
        if constexpr (std::is_same_v<Hipc::KPort, T>) {
            if (count >= 200)
                throw std::bad_alloc{};
        }

        count++;
        auto *result=new (NextObject()) T(std::forward<Args>(args)...);
        return result;
    }
    void Deallocate(T *obj) {
        count--;
        if constexpr (std::is_destructible_v<T>)
            obj->~T();
        FreeObject(obj);
    }
private:
    uint64_t count=0;
};
class KObjectAllocator {
public:
    KObjectAllocator();

    template <typename T>
    void CreateSlabOf(std::optional<KSlabHeap<T>> &slab_heap, auto &array) {
        slab_heap.emplace(array.data(), array.size() / sizeof(T));
    }

    template <typename T>
    KSlabHeap<T> CreateSlabOf(void *start, uint64_t count) {
        return KSlabHeap<T>(start, count);
    }
    template <typename T, typename ... Args>
    T * Allocate(Args && ...args) {
        std::scoped_lock lock(mutex);
        if constexpr (std::is_same_v<Hipc::KPort, T>) {
            return kport_slab->Allocate(std::forward<Args>(args)...);
        } else if constexpr (std::is_same_v<Process::KProcess, T>) {
            return kprocess_slab->Allocate(std::forward<Args>(args)...);
        } else if constexpr (std::is_same_v<Process::KThread, T>) {
            return kthread_slab->Allocate(std::forward<Args>(args)...);
        }
        return nullptr;
    }
    template <typename T>
    void Deallocate(T *obj) {
        std::scoped_lock lock(mutex);
        if constexpr (std::is_same_v<Hipc::KPort, T>) {
            kport_slab->Deallocate(obj);
        } else if constexpr (std::is_same_v<Process::KProcess, T>) {
            kprocess_slab->Deallocate(obj);
        } else if constexpr (std::is_same_v<Process::KThread, T>) {
            kthread_slab->Deallocate(obj);
        }
    }

private:
    std::optional<KSlabHeap<Process::KProcess>> kprocess_slab;
    std::optional<KSlabHeap<Process::KThread>> kthread_slab;
    std::optional<KSlabHeap<Hipc::KPort>> kport_slab;
    std::recursive_mutex mutex;
};
}
