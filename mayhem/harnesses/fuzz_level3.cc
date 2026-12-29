// NEXRAD Level 3 product loader: WMO header, message header, product description, symbology, packets.
#include <scwx/wsr88d/level3_file.hpp>

#include <sstream>
#include <string>

#include "common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { return QuietLogs(); }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
   std::istringstream is(std::string(reinterpret_cast<const char*>(data), size));
   scwx::wsr88d::Level3File file;
   file.LoadData(is);
   file.wmo_header();
   file.message();
   return 0;
}
