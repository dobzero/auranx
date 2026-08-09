#include "maxwell_gpu.h"
#include "engines/third_d/third_d.h"
#include "engines/compute/compute.h"
namespace Auranx::Gpu {
const std::unique_ptr<Engines::Engine> & MaxwellGpu::GetSubchannel(uint32_t id) {
    if (engines.contains(id))
        return engines[id];
    auto n_engine= [id] -> std::unique_ptr<Engines::Engine> {
        switch (id) {
            case Engines::EngineType::MAXWELL_B:
                return std::make_unique<Engines::Third_D::ThirdD>();
            case Engines::EngineType::MAXWELL_COMPUTE_B:
                return std::make_unique<Engines::Compute::Compute>();
            default:
                return nullptr;
        }
    }();
    engines.emplace(id, std::move(n_engine));
    return engines[id];
}
}
