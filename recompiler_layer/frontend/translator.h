#pragma once
#include <smmintrin.h>
#include "recompiler_layer/ir/ir_types.h"

namespace Auranx::RecompilerLayer {
class Recompiler;
}

class Crc32 {
public:
    Crc32(const uint8_t * input, const uint64_t size) {
        uint32_t result=0xFFFFFFFF;
        uint64_t i =0;
        for (; size - i >= 4; i += 4) {
            result = _mm_crc32_u32(result, *reinterpret_cast<const uint32_t*>(&input[i]));
        }
        while (i < size)
            result = _mm_crc32_u8(result, input[i++]);
        crc=result^0xFFFFFFFF;
    }
    uint32_t crc=0;
};

namespace Auranx::RecompilerLayer::Frontend {
void FetchIr(Ir::Ir &ir_output, uint32_t);

class Translator {
public:
    explicit Translator(Ir::IrListBuffer &irlist, Recompiler & recompiler);

    Ir::IrListBuffer &ir_out_buffer;
    uint32_t translator_crc;
};
bool IsBranchInstruction(uint32_t instruction);
bool IsConstantInstruction(uint32_t instruction);
}
