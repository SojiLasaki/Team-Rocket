#include "pass1/pass1.h"
#include <cstdlib>
#include <iostream>
#include <string>
#include "pass2/pass2.h"
#include "intermediate/runIntermediate.h"

int main(int argc, char* argv[]) {
    const char* configuredInput = std::getenv("ASSEMBLY_FILE");
    std::string sourcePath;
    if (argc == 2) {
        sourcePath = argv[1];
    } else if (argc == 1 && configuredInput != nullptr && configuredInput[0] != '\0') {
        sourcePath = configuredInput;
    } else {
        std::cerr << "Usage: " << argv[0]
                  << " <assembly-source-file> (or set ASSEMBLY_FILE)\n";
        return 2;
    }

    if (runPass1(sourcePath) != 0) {
        return 1;
    }

    if (runIntermediate(sourcePath) != 0) {
        return 1;
    }

    if (runPass2(sourcePath) != 0) {
        return 1;
    }

    return 0;
}
