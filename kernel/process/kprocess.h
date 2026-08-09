#pragma once
#include <inplace_vector>
#include <functional>
#include <cstring>

#include "file_descriptor_handler.h"
#include "kernel/kauto.h"
#include "kthread.h"

namespace Auranx::Services {
class Service;
}
namespace Auranx::Kernel::Process {

enum class ProcessState {
    ProcessEvent_Running,
    ProcessEvent_Exited,
    ProcessEvent_DebugDetached,
    ProcessEvent_DebugSuspended,
    ProcessEvent_Crashed
};

template<uint64_t Size=256>
struct String {
    using type_char=char;
    explicit String(const std::string_view &string_view) {
        std::ranges::copy(string_view, std::back_inserter(this->char_array));
    }
    explicit String(const char * strptr) {
        strlcpy(char_array.data(), strptr, this->char_array.size());
    }
    auto & operator =(const char * strptr) {
        strlcpy(char_array.data(), strptr, this->char_array.size());
        return *this;
    }

    explicit operator std::string_view() {
        return std::string_view{char_array.data(), strlen(char_array.data())};
    }

    std::inplace_vector<type_char, Size> char_array{};
};

enum class MemoryPermission : uint32_t {
    Read = 0,
    Write = 1,
    Execute = 2,
};

class KProcess : public KAutoObject {
    public:
    explicit KProcess(Kernel *kernel) : KAutoObject(AutoType::KProcess, kernel) {}
    explicit KProcess(Kernel *kernel, const std::shared_ptr<Services::Service> &service);

    ~KProcess();

    void Start();
    void Kill();

    void * MapMemory(void *dest_addr, void *src_addr, uint64_t size);
    void UnmapMemory(void *dest_addr, const void *src_addr, uint64_t size);
    void SetMemoryPermission(void *addr, uint64_t size, uint32_t permission);

    std::function<void()> service_loop;
    FileDescriptorHandler files_table;

    String<64> name_or_service{"Application"};

    uint32_t pid={};
    bool is_system{};
    ProcessState this_p_state{ProcessState::ProcessEvent_Exited};
    std::vector<std::tuple<void*, void*, uint64_t>> allocations;
private:
    std::array<uint64_t, 4> entropy_arr{};
    std::list<KThread *> thread_list;
};
}
