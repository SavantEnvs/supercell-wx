// IEM and NWS API JSON deserializers, as the providers run them
// (iem_api_provider.cpp, nws_api_provider.cpp): ReadJsonString + try_value_to<T>.
// The first byte picks the target type.
#include <scwx/types/iem_types.hpp>
#include <scwx/types/nws_types.hpp>
#include <scwx/util/json.hpp>

#include <boost/json.hpp>

#include <string>

#include "common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { return QuietLogs(); }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
   if (size < 1)
   {
      return -1;
   }
   const std::string_view body(reinterpret_cast<const char*>(data + 1), size - 1);
   const boost::json::value json = scwx::util::json::ReadJsonString(body);
   using namespace scwx::types;
   switch (data[0] % 5)
   {
   case 0: (void) boost::json::try_value_to<iem::AfosList>(json); break;
   case 1: (void) boost::json::try_value_to<iem::BadRequest>(json); break;
   case 2: (void) boost::json::try_value_to<iem::ValidationError>(json); break;
   case 3: (void) boost::json::try_value_to<nws::ObservationStationCollection>(json); break;
   default: (void) boost::json::try_value_to<nws::ErrorResponse>(json); break;
   }
   return 0;
}
