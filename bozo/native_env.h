#pragma once
// Environment switches (diagnostics, traces, test hooks), read once per call site.
//
// std::getenv takes the C runtime's environment lock and scans every variable by name. Called on each draw and each
// native site, that came to 3.1% of the game thread in a 16:9 window profile (slot 0, 2026-12-06). The port never
// changes these variables while it runs, so the first read is kept. The value is copied, since a later _putenv may
// free the runtime's own copy.
#include <cstdlib>
#include <optional>
#include <string>

#define VP2S_ENV(name) ([]()->const char *{ \
    static const std::optional<std::string> value=[]()->std::optional<std::string>{ \
        if(const char *v=std::getenv(name))return std::string(v);return std::nullopt;}(); \
    return value?value->c_str():nullptr;}())
