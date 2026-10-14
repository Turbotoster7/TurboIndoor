#pragma once
#include "esp_console.h"


void initConsole();

// Used by the *_commands.cpp files
void registerCommand(const char* name, esp_console_cmd_func_t func, const char* help, const char* hint = nullptr, void* argtable = nullptr);
void registerSystemCommands();
void registerNetworkCommands();
