#include "types.h"

std::string Auranx::Fs::File::GetAllLines() const {
    std::string result;
    result.resize(GetSize());
    Read(result.data(), result.size(), 0);
    return result;
}
