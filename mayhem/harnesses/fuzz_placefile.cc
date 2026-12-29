// GR placefile text parser.
#include <scwx/gr/placefile.hpp>

#include <sstream>
#include <string>

#include "common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { return QuietLogs(); }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
   std::istringstream is(std::string(reinterpret_cast<const char*>(data), size));
   scwx::gr::Placefile::Load("fuzz", is);
   return 0;
}
