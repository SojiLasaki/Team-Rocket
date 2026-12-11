#pragma once
#include <string>

int runPass2(const std::string& sourcePath);

// Shared encoder used by the intermediate pass and final object-program writer.
std::string encodeObjectCode(const std::string& opcodeHex, int format,
                             int n, int i, int x, int b, int p, int e,
                             const std::string& targetHex);
