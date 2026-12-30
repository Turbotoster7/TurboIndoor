#pragma once
#include "esp_console.h"
#include <cstdarg>
#include <cstdio>
#include <string>

using CommandFunc = int (*)(int argc, char** argv, std::string& reply);

__attribute__((format(printf, 2, 3)))
inline void appendf(std::string& out, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    va_list copy;
    va_copy(copy, args);
    int len = vsnprintf(nullptr, 0, fmt, copy); // first pass only measures the length
    va_end(copy);
    if (len > 0)
    {
        size_t old = out.size();
        out.resize(old + len);
        vsnprintf(&out[old], len + 1, fmt, args); // +1 for the '\0' std::string keeps after the end
    }
    va_end(args);
}


void initConsole();

// Used by the *_commands.cpp files
void registerCommand(const char* name, CommandFunc func, const char* help, const char* hint = nullptr, void* argtable = nullptr);

void registerSystemCommands();
void registerNetworkCommands();
int runRemoteCommand(const std::string& line, std::string& reply);