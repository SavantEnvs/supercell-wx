// Color table (.pal) text parser.
#include <scwx/common/color_table.hpp>

#include <sstream>
#include <string>

#include "common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { return QuietLogs(); }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
   std::istringstream is(std::string(reinterpret_cast<const char*>(data), size));
   auto ct = scwx::common::ColorTable::Load(is);
   if (ct != nullptr)
   {
      ct->Color(0);
      ct->Color(50);
   }
   return 0;
}
