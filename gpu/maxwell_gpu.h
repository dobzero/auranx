#pragma once
#include <cstdint>
#include <flat_map>
#include <memory>

#include "engines/engine.h"
namespace Auranx::Gpu {
class MaxwellGpu {
    public:
    MaxwellGpu()=default;

    const std::unique_ptr<Engines::Engine> & GetSubchannel(uint32_t id);

    std::flat_map<uint32_t, std::unique_ptr<Engines::Engine>> engines;
};
}