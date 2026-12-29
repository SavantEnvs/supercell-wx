// ONDAS dir.list plain-text parser.
#include <scwx/types/ondas_types.hpp>

#include <string>

#include "common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { return QuietLogs(); }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
   scwx::types::ondas::ParseOndasDirList(std::string(reinterpret_cast<const char*>(data), size));
   return 0;
}
