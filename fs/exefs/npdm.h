#pragma once
#include "fs/types.h"

namespace Auranx::Fs::Exefs {
class Npdm {
    public:
    explicit Npdm(const std::shared_ptr<File> &npdm_file);
};
}
