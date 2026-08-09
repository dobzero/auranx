#pragma once
#include <memory>

#include "arbitrary_core.h"
#include "services/service.h"
#include "process_manager.h"
#include "crypto/keys_set.h"
#include "loaders/loader.h"
#include "kernel/types.h"
#include "fs/home_dirs.h"

namespace Auranx::Hos {
class Horizon {
public:
    explicit Horizon(Fs::HomeDirs &dirs);
    ~Horizon();

    void ReloadHos();
    void SortFirstApp();
    void DoLoad() const;
    void RegisterService(uint64_t value);
    void SetLoaderFilter(Loaders::LoaderType, bool enable);
    void NullifyFilters();

    void ListProcs() const;
    void Start();
    void Stop();

    Fs::HomeDirs &aura_dirs;
    std::shared_ptr<Crypto::KeysSet> keys_set;
    std::optional<ArbitraryCore> system_multi_cores;
private:

    std::shared_ptr<Kernel::Kernel> kernel;
    std::shared_ptr<Loaders::Loader> loader_current;

    ProcessManager process_manager;
    Services::ServiceStorage services_storage;

    std::vector<Loaders::LoaderType> loader_filter_types;
};
}
