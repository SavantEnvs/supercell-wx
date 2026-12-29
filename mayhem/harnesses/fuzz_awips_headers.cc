// AWIPS header parsers. The first byte picks the parser: WMO header, UGC (one string per line), PVTEC.
#include <scwx/awips/pvtec.hpp>
#include <scwx/awips/ugc.hpp>
#include <scwx/awips/wmo_header.hpp>

#include <sstream>
#include <string>
#include <vector>

#include "common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { return QuietLogs(); }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
   if (size < 1)
   {
      return -1;
   }
   const std::string rest(reinterpret_cast<const char*>(data + 1), size - 1);
   switch (data[0] % 3)
   {
   case 0:
   {
      std::istringstream is(rest);
      scwx::awips::WmoHeader header;
      header.Parse(is);
      break;
   }
   case 1:
   {
      std::vector<std::string> lines;
      std::istringstream       is(rest);
      std::string              line;
      while (std::getline(is, line))
      {
         lines.push_back(line);
      }
      scwx::awips::Ugc ugc;
      ugc.Parse(lines);
      break;
   }
   default:
   {
      scwx::awips::PVtec pvtec;
      pvtec.Parse(rest);
      break;
   }
   }
   return 0;
}
