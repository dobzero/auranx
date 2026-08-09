#pragma once
#include <cstdint>
namespace Auranx::Gpu::Engines {
class Engine {
public:
    explicit Engine(const uint32_t id) : id_type(id) {}
    uint32_t id_type;
};
enum EngineType {
    MAXWELL_B=0xB197,
    MAXWELL_COMPUTE_B=0xB1C0,
    KEPLER_INLINE_TO_MEMORY_B,
    FERMI_TWOD_A,
    MAXWELL_DMA_COPY_A,
    MAXWELL_CHANNEL_GPFIFO_A
};
// https://switchbrew.org/wiki/GPU_Classes


class Inline final : public Engine {}; // KEPLER_INLINE_TO_MEMORY_B
class TwoD final : public Engine {}; // FERMI_TWOD_A
class Copy final : public Engine {}; // MAXWELL_DMA_COPY_A
}