#pragma once

#include "../service.h"
namespace Auranx::Services::Pm {
class Pm final : public Service {
public:
    explicit Pm(std::uint64_t value);
    void SubmitServiceCommand() override;
};
}