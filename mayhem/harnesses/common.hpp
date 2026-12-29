// Shared by the harnesses: keep spdlog quiet so fuzzing isn't bound by log output.
#pragma once
#include <spdlog/spdlog.h>

static int QuietLogs()
{
   spdlog::set_level(spdlog::level::off);
   return 0;
}
