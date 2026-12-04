#include "webgl3d/core/Log.h"

#include <cstdio>

namespace webgl3d::log {

void Write(Level level, std::string_view message)
{
    const char* prefix = "[info] ";
    FILE* stream = stdout;
    switch (level) {
    case Level::Info: break;
    case Level::Warning: prefix = "[warn] "; stream = stderr; break;
    case Level::Error: prefix = "[eroare] "; stream = stderr; break;
    }
    std::fprintf(stream, "%s%.*s\n", prefix, static_cast<int>(message.size()), message.data());
    std::fflush(stream);
}

} // namespace webgl3d::log
