// NEXRAD Level 2 (Archive II) loader: volume header, LDM records, message factory, sweep indexing.
#include <scwx/wsr88d/ar2v_file.hpp>
#include <scwx/wsr88d/rda/digital_radar_data.hpp>

#include <chrono>
#include <sstream>
#include <string>

#include "common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { return QuietLogs(); }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
   std::istringstream is(std::string(reinterpret_cast<const char*>(data), size));
   scwx::wsr88d::Ar2vFile file;
   file.LoadData(is);

   // Exercise the sweep computation on whatever was indexed.
   file.message_count();
   file.start_time();
   file.end_time();
   file.vcp_data();
   for (auto& [k, scan] : file.radar_data())
   {
      (void) k;
      (void) scan;
   }
   for (auto type : {scwx::wsr88d::rda::DataBlockType::MomentRef,
                     scwx::wsr88d::rda::DataBlockType::MomentVel})
   {
      file.GetElevationScan(type, 0.5f, file.start_time());
   }
   return 0;
}
