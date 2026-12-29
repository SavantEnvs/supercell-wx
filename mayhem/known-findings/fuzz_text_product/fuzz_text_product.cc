// AWIPS text product file: WMO header, UGC, PVTEC, coded location, impact based warnings.
//
// Kept as a record, NOT built and NOT a Mayhem target (see README.md here):
// TryParseSegmentHeader (wxdata/source/scwx/awips/text_product_message.cpp)
// loops forever on an ETX after a multi-line UGC string, so the run cannot
// finish. Build it from mayhem/harnesses/ (it uses common.hpp) to reproduce.
#include <scwx/awips/text_product_file.hpp>

#include <sstream>
#include <string>

#include "common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { return QuietLogs(); }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
   std::istringstream is(std::string(reinterpret_cast<const char*>(data), size));
   scwx::awips::TextProductFile file;
   file.LoadData("fuzz", is);
   for (auto& m : file.messages())
   {
      (void) m;
   }
   return 0;
}
