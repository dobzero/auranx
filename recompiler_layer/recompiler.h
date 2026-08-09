#pragma once
#include <unordered_map>
#include <cstdint>
#include "types.h"
namespace Auranx::RecompilerLayer {
namespace Backend {
    class Compiler;
}
enum class CompilationResult {
    Success,
    NoMoreInstructions,
    Failed,
};
class Recompiler : public UserCallbacks {
public:
    bool IsCompiled(uint64_t search_pc);

    void GetJumpPlaceholders(BlockOfCode list_asm, const Backend::Compiler &compiler);

    void FixupJumpTable();

    CompilationResult Compile(uint64_t pc);
    void Execute(uint64_t pc);

    void Run();


    std::unordered_map<uint64_t, ControlFlowGraph> cfg_table_map;
    std::list<uint64_t> last_pc_update;

    StateMachine state_machine;
    uint64_t executions=0;

    struct PatchInfo {
        void *jumpptr{};
        uint64_t current_pc{};
        BlockOfCode sync_super_block{}; // sync purposes
    };
    std::unordered_map<uint64_t, PatchInfo> pc_to_patch;
private:
    BlockBuilder block_builder;
};
}
