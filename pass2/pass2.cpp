#include "pass2.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../path_helper.h"

namespace {
using json = nlohmann::json;

struct ObjectBytes {
    unsigned long address;
    std::string hex;
};

unsigned long hexNumber(const json &record, const char *field,
                        const char *legacyField = nullptr) {
    const json *value = nullptr;
    if (record.contains(field)) {
        value = &record.at(field);
    } else if (legacyField && record.contains(legacyField)) {
        value = &record.at(legacyField);
    }
    if (!value || value->is_null()) {
        throw std::runtime_error(std::string("Missing field '") + field + "'");
    }

    std::string text = value->is_string() ? value->get<std::string>() : value->dump();
    if (text.empty()) {
        throw std::runtime_error(std::string("Empty hexadecimal field '") + field + "'");
    }
    if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text.erase(0, 2);
    }
    try {
        size_t parsed = 0;
        const unsigned long result = std::stoul(text, &parsed, 16);
        if (parsed != text.size()) throw std::runtime_error("trailing characters");
        return result;
    } catch (const std::exception &) {
        throw std::runtime_error(std::string("Invalid hexadecimal field '") + field + "': " + text);
    }
}

int bit(const json &record, const char *field) {
    if (!record.contains(field)) return 0;
    const std::string value = record.at(field).is_string()
        ? record.at(field).get<std::string>()
        : record.at(field).dump();
    if (value == "0") return 0;
    if (value == "1") return 1;
    throw std::runtime_error(std::string("Field '") + field + "' must be 0 or 1");
}

std::string paddedHex(unsigned long value, int width) {
    std::ostringstream out;
    out << std::uppercase << std::hex << std::setfill('0') << std::setw(width) << value;
    return out.str();
}

std::string upper(std::string value) {
    for (char &ch : value) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return value;
}

int formatOf(const json &record) {
    if (!record.contains("format")) throw std::runtime_error("Missing field 'format'");
    const std::string value = record.at("format").is_string()
        ? record.at("format").get<std::string>()
        : record.at("format").dump();
    try {
        size_t parsed = 0;
        const int result = std::stoi(value, &parsed);
        if (parsed != value.size()) throw std::runtime_error("trailing characters");
        return result;
    } catch (const std::exception &) {
        throw std::runtime_error("Invalid instruction format: " + value);
    }
}

std::string format2Registers(const json &record) {
    if (record.contains("targetFeild") && !record.at("targetFeild").get<std::string>().empty()) {
        return paddedHex(hexNumber(record, "targetFeild"), 2);
    }

    static const std::unordered_map<std::string, unsigned long> registers = {
        {"A", 0}, {"X", 1}, {"L", 2}, {"B", 3}, {"S", 4},
        {"T", 5}, {"F", 6}, {"PC", 8}, {"SW", 9}
    };
    std::string operand = record.value("operand", std::string());
    const size_t comma = operand.find(',');
    const std::string first = upper(operand.substr(0, comma));
    const std::string second = comma == std::string::npos
        ? std::string("A") : upper(operand.substr(comma + 1));
    auto a = registers.find(first);
    auto b = registers.find(second);
    if (a == registers.end() || b == registers.end()) {
        throw std::runtime_error("Invalid format 2 register operand: " + operand);
    }
    return paddedHex((a->second << 4) | b->second, 2);
}

std::string objectCode(const json &record, int format) {
    const std::string opcodeField = record.contains("opCodeHexNumber") &&
                                    !record.at("opCodeHexNumber").get<std::string>().empty()
        ? "opCodeHexNumber" : "opCode";
    const unsigned long opcode = hexNumber(record, opcodeField.c_str());

    if (format == 1) return paddedHex(opcode, 2);
    if (format == 2) return paddedHex(opcode, 2) + format2Registers(record);
    if (format != 3 && format != 4) {
        throw std::runtime_error("Unsupported instruction format: " + std::to_string(format));
    }

    const int n = bit(record, "n");
    const int i = bit(record, "i");
    const int x = bit(record, "x");
    const int b = bit(record, "b");
    const int p = bit(record, "p");
    const int e = bit(record, "e");
    if (format == 3 && e != 0) throw std::runtime_error("Format 3 instruction has e=1");
    if (format == 4 && (e != 1 || b != 0 || p != 0)) {
        throw std::runtime_error("Format 4 requires e=1 and b=p=0");
    }
    if (b && p) throw std::runtime_error("Instruction cannot set both b and p");

    const unsigned long target = hexNumber(record, "targetFeild", "targetField");
    const unsigned long targetMask = format == 3 ? 0xFFFUL : 0xFFFFFUL;
    const unsigned long niOpcode = ((opcode & 0xFCUL) | (n << 1) | i);
    const unsigned long xbpe = (x << 3) | (b << 2) | (p << 1) | e;
    const unsigned long code = format == 3
        ? (niOpcode << 16) | (xbpe << 12) | (target & targetMask)
        : (niOpcode << 24) | (xbpe << 20) | (target & targetMask);
    return paddedHex(code, format * 2);
}
}

int runPass2(const std::string &sourcePath) {
    const std::string stem = inputStem(sourcePath);
    const std::string inputPath = stem + "_intermediate.json";
    const std::string outputPath = stem + "_object_code.txt";

    try {
        std::ifstream input(inputPath);
        if (!input) throw std::runtime_error("Cannot open intermediate file: " + inputPath);
        const json instructions = json::parse(input);
        if (!instructions.is_array() || instructions.empty()) {
            throw std::runtime_error("Intermediate JSON must be a non-empty array");
        }

        const unsigned long start = hexNumber(instructions.front(), "locationCounter");
        unsigned long end = start;
        std::string programName = instructions.front().value(
            "programName", instructions.front().value("symbol", std::string("NONAME")));
        if (programName.empty()) programName = "NONAME";
        if (programName.size() > 6) programName.resize(6);

        std::vector<ObjectBytes> bytes;
        for (const json &record : instructions) {
            const int format = formatOf(record);
            const unsigned long address = hexNumber(record, "locationCounter");
            if (record.contains("ErrorFlag") && !record.at("ErrorFlag").get<std::string>().empty()) {
                throw std::runtime_error("Pass 1/intermediate reported an error for " +
                                         record.value("opCode", std::string("record")) + ": " +
                                         record.at("ErrorFlag").get<std::string>());
            }
            if (format == 0) {
                if (record.contains("programCounter")) {
                    end = std::max(end, hexNumber(record, "programCounter"));
                }
                continue; // RESB/RESW and other storage directives emit no object bytes.
            }
            if (format < 1 || format > 4) {
                throw std::runtime_error("Unsupported instruction format: " + std::to_string(format));
            }
            const std::string code = objectCode(record, format);
            bytes.push_back({address, code});
            end = std::max(end, address + static_cast<unsigned long>(format));
            if (record.contains("programCounter")) {
                end = std::max(end, hexNumber(record, "programCounter"));
            }
        }

        std::ofstream output(outputPath, std::ios::trunc);
        if (!output) throw std::runtime_error("Cannot create object-code file: " + outputPath);
        output << "H" << std::left << std::setfill(' ') << std::setw(6) << programName
               << std::right << paddedHex(start, 6) << paddedHex(end - start, 6) << '\n';

        size_t pos = 0;
        while (pos < bytes.size()) {
            const unsigned long recordStart = bytes[pos].address;
            unsigned long expected = recordStart;
            std::string text;
            int byteCount = 0;
            while (pos < bytes.size() && byteCount + static_cast<int>(bytes[pos].hex.size() / 2) <= 30 &&
                   bytes[pos].address == expected) {
                const int instructionBytes = static_cast<int>(bytes[pos].hex.size() / 2);
                text += bytes[pos].hex;
                byteCount += instructionBytes;
                expected += static_cast<unsigned long>(instructionBytes);
                ++pos;
            }
            output << "T" << paddedHex(recordStart, 6) << paddedHex(byteCount, 2) << text << '\n';
        }
        output << "E" << paddedHex(start, 6) << '\n';
        if (!output) throw std::runtime_error("Failed while writing object-code file: " + outputPath);
        std::cout << "Wrote object code to " << outputPath << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Pass 2 failed: " << error.what() << '\n';
        return 1;
    }
}
