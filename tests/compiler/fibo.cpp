
#include "just_in_time_default.h"

Auranx::RecompilerLayer::Jit::Jit() : Arm64Compiler(memory) {


}
int main() {
    Auranx::RecompilerLayer::Jit jit_;
    using namespace Auranx::RecompilerLayer;
    jit_.jit_super=&jit_;
    jit_.SetRegister(Arm64Registers::Counter, 0);

    jit_.DeduceTicks(1000);
    jit_.Run();

    [[maybe_unused]] auto pc_result=jit_.GetRegister(Arm64Registers::Counter);
}
