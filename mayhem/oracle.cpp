// Known-answer functional oracle for the wxdata parsers (run by mayhem/test.sh).
// Built by build.sh with the project's normal flags (no sanitizers).
#include <scwx/awips/pvtec.hpp>
#include <scwx/awips/ugc.hpp>
#include <scwx/awips/wmo_header.hpp>
#include <scwx/common/color_table.hpp>

#include <chrono>
#include <iostream>
#include <sstream>

static int passed = 0, failed = 0;

#define CHECK(cond)                                                          \
   do                                                                        \
   {                                                                         \
      if (cond)                                                              \
         ++passed;                                                           \
      else                                                                   \
      {                                                                      \
         ++failed;                                                           \
         std::cerr << "FAIL " << __LINE__ << ": " #cond << std::endl;        \
      }                                                                      \
   } while (0)

int main()
{
   using namespace scwx;
   using namespace std::chrono;

   {
      awips::PVtec pvtec;
      CHECK(pvtec.Parse("/O.NEW.KLIX.TO.W.0032.210606T1501Z-210606T1600Z/"));
      CHECK(pvtec.fixed_identifier() == awips::PVtec::ProductType::Operational);
      CHECK(pvtec.action() == awips::PVtec::Action::New);
      CHECK(pvtec.office_id() == "KLIX");
      CHECK(pvtec.phenomenon() == awips::Phenomenon::Tornado);
      CHECK(pvtec.significance() == awips::Significance::Warning);
      CHECK(pvtec.event_tracking_number() == 32);
      CHECK(pvtec.event_begin() ==
            sys_days {2021y / June / 6d} + hours {15} + minutes {1});
      CHECK(pvtec.event_end() ==
            sys_days {2021y / June / 6d} + hours {16});
   }
   {
      awips::PVtec pvtec;
      CHECK(pvtec.Parse("/O.EXT.KJAN.FF.W.0023.000000T0000Z-210606T1700Z/"));
      CHECK(pvtec.action() == awips::PVtec::Action::ExtendedInTime);
      CHECK(pvtec.phenomenon() == awips::Phenomenon::FlashFlood);
      CHECK(pvtec.event_tracking_number() == 23);
   }
   {
      awips::Ugc ugc;
      ugc.Parse({"NDZ001>054-222115-"});
      CHECK(ugc.states() == std::vector<std::string> {"ND"});
      CHECK(ugc.fips_ids().size() == 54u);
      CHECK(ugc.fips_ids()[0] == "NDZ001");
      CHECK(ugc.fips_ids()[53] == "NDZ054");
      CHECK(ugc.product_expiration() == "222115");
   }
   {
      awips::Ugc ugc;
      ugc.Parse({"COZALL-220000-"});
      CHECK(ugc.fips_ids().size() == 1u);
      CHECK(ugc.fips_ids()[0] == "COZ000");
      CHECK(ugc.product_expiration() == "220000");
   }
   {
      std::stringstream   ss {"887\nWFUS54 KOUN 280044\nTOROUN"};
      awips::WmoHeader    header;
      CHECK(header.Parse(ss));
      CHECK(header.sequence_number() == "887");
      CHECK(header.data_type() == "WF");
      CHECK(header.geographic_designator() == "US");
      CHECK(header.bulletin_id() == "54");
      CHECK(header.icao() == "KOUN");
      CHECK(header.date_time() == "280044");
      CHECK(header.product_category() == "TOR");
      CHECK(header.product_designator() == "OUN");
   }
   {
      std::istringstream is {"Product: Reflectivity\nUnits: dBZ\nScale: 1\n"
                             "Color: 10 0 0 255\nColor: 30 0 255 0\n"
                             "Color: 50 255 0 0\n"};
      auto               ct = common::ColorTable::Load(is);
      CHECK(ct != nullptr);
      if (ct != nullptr)
      {
         CHECK(ct->Color(10) == boost::gil::rgba8_pixel_t(0, 0, 255, 255));
         CHECK(ct->Color(30) == boost::gil::rgba8_pixel_t(0, 255, 0, 255));
         CHECK(ct->Color(50) == boost::gil::rgba8_pixel_t(255, 0, 0, 255));
      }
   }

   // Machine-readable result for test.sh
   std::cout << "ORACLE passed=" << passed << " failed=" << failed << std::endl;
   return failed == 0 ? 0 : 1;
}
