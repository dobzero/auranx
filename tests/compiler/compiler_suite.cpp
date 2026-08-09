
#include "just_in_time_default.h"

Auranx::RecompilerLayer::Jit::Jit() : Arm64Compiler(memory) {
    for (size_t i=0;i<16;i++)
        Nop();
    B(Goto<int32_t>(".L_done:"));
    AddLabel(".count.1:");
    Svc(0x100);
    Svc(0x45);
    B(Goto<int32_t>(".count.1:"));
    AddLabel(".L_done:");
    Svc(67);
    Svc(67);
    Svc(67);
    Svc(67);
    Svc(67);
    Svc(67);
    Svc(67);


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
