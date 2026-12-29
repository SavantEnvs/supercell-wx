// Environment stand-in for network/ntp_client.cpp (UDP socket client; its fmt chrono format
// string also doesn't compile against Debian's fmt 10). scwx::util::time::now() already handles a
// null client by using the plain system clock. Linked only into builds, never into upstream.
#include <scwx/network/ntp_client.hpp>

namespace scwx::network
{
std::shared_ptr<NtpClient> NtpClient::Instance() { return nullptr; }
std::chrono::system_clock::duration NtpClient::time_offset() const { return {}; }
} // namespace scwx::network
