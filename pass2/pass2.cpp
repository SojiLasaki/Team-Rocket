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

std::string encodeObjectCode(const std::string& opcodeHex, int format,
                             int n, int i, int x, int b, int p, int e,
                             const std::string& targetHex) {
    json record = {
        {"opCodeHexNumber", opcodeHex},
        {"n", std::to_string(n)}, {"i", std::to_string(i)},
        {"x", std::to_string(x)}, {"b", std::to_string(b)},
        {"p", std::to_string(p)}, {"e", std::to_string(e)},
        {"targetFeild", targetHex}
    };
    return objectCode(record, format);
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
        std::ofstream output(outputPath, std::ios::trunc);
        if (!output) throw std::runtime_error("Cannot create object-code file: " + outputPath);

        struct Section { std::string name; std::vector<json> records; };
        std::vector<Section> sections;
        std::unordered_map<std::string, size_t> sectionIndex;
        for (const json& record : instructions) {
            std::string name = record.value("sectionName", std::string());
            if (name.empty()) name = instructions.front().value("symbol", std::string("NONAME"));
            auto inserted = sectionIndex.emplace(name, sections.size());
            if (inserted.second) sections.push_back({name, {}});
            sections[inserted.first->second].records.push_back(record);
        }

        for (size_t sectionNumber = 0; sectionNumber < sections.size(); ++sectionNumber) {
            const Section& section = sections[sectionNumber];
            std::string sectionName = section.name;
            if (sectionName.empty()) sectionName = "NONAME";
            if (sectionName.size() > 6) sectionName.resize(6);
            unsigned long start = hexNumber(section.records.front(), "locationCounter");
            unsigned long end = start;
            std::unordered_map<std::string, unsigned long> labels;
            std::vector<std::string> definitions, references;
            std::vector<ObjectBytes> bytes;
            std::vector<std::string> modifications;
            std::string executionSymbol;

            auto splitNames = [](std::string text) {
                std::vector<std::string> result;
                std::stringstream stream(text);
                std::string part;
                while (std::getline(stream, part, ',')) {
                    part.erase(std::remove_if(part.begin(), part.end(), [](unsigned char c){ return std::isspace(c); }), part.end());
                    if (!part.empty()) result.push_back(part);
                }
                return result;
            };
            auto opName = [](const json& record) { return upper(record.value("opCode", std::string())); };
            auto targetSymbol = [](std::string operand) {
                if (!operand.empty() && (operand[0] == '+' || operand[0] == '#' || operand[0] == '@')) operand.erase(operand.begin());
                const size_t comma = operand.find(',');
                if (comma != std::string::npos) operand.resize(comma);
                return operand;
            };
            auto nameField = [](std::string name) {
                std::ostringstream field;
                field << std::left << std::setw(6) << name.substr(0, 6);
                return field.str();
            };

            for (const json& record : section.records) {
                const int format = formatOf(record);
                const unsigned long address = hexNumber(record, "locationCounter");
                const std::string op = opName(record);
                const std::string operand = record.value("operand", std::string());
                if (record.contains("ErrorFlag") && !record.at("ErrorFlag").get<std::string>().empty()) {
                    throw std::runtime_error("Pass 1/intermediate reported an error for " +
                                             op + ": " + record.at("ErrorFlag").get<std::string>());
                }
                if (!record.value("symbol", std::string()).empty()) labels[record.value("symbol", std::string())] = address;
                if (op == "EXTDEF") {
                    auto names = splitNames(operand); definitions.insert(definitions.end(), names.begin(), names.end());
                } else if (op == "EXTREF") {
                    auto names = splitNames(operand); references.insert(references.end(), names.begin(), names.end());
                } else if (op == "END") {
                    executionSymbol = operand;
                }

                if (op == "RESB" || op == "RESW") {
                    const unsigned long count = std::stoul(operand);
                    end = std::max(end, address + count * (op == "RESW" ? 3UL : 1UL));
                    continue;
                }
                if (format == 0) {
                    const std::string data = record.value("objectCode", std::string());
                    if (data.empty() || data == "0") continue;
                    bytes.push_back({address, upper(data)});
                    end = std::max(end, address + static_cast<unsigned long>(data.size() / 2));
                    if (op == "WORD") {
                        const size_t minus = operand.find('-');
                        const size_t plus = operand.find('+');
                        const size_t split = minus != std::string::npos ? minus : plus;
                        if (split != std::string::npos) {
                            const std::string left = operand.substr(0, split);
                            const std::string right = operand.substr(split + 1);
                            if (std::find(references.begin(), references.end(), left) != references.end())
                                modifications.push_back("M" + paddedHex(address, 6) + "06+" + left);
                            if (std::find(references.begin(), references.end(), right) != references.end())
                                modifications.push_back("M" + paddedHex(address, 6) + "06" + (operand[split] == '-' ? "-" : "+") + right);
                        }
                    }
                    continue;
                }
                if (format < 1 || format > 4) throw std::runtime_error("Unsupported instruction format: " + std::to_string(format));
                std::string code = record.value("objectCode", std::string());
                if (code.empty() || code == "0") code = objectCode(record, format);
                else code = upper(code);
                bytes.push_back({address, code});
                end = std::max(end, address + static_cast<unsigned long>(format));
                if (format == 4) {
                    const std::string symbol = targetSymbol(operand);
                    const bool numeric = !symbol.empty() && symbol.find_first_not_of("0123456789") == std::string::npos;
                    if (!numeric && !symbol.empty()) {
                        const bool external = std::find(references.begin(), references.end(), symbol) != references.end();
                        modifications.push_back("M" + paddedHex(address + 1, 6) + "05+" + (external ? symbol : sectionName));
                    }
                }
            }

            if (sectionNumber == 0 && !executionSymbol.empty()) {
                auto entry = labels.find(executionSymbol);
                if (entry != labels.end()) start = entry->second;
            }
            output << "H" << std::left << std::setfill(' ') << std::setw(6) << sectionName
                   << std::right << paddedHex(0, 6) << paddedHex(end, 6) << '\n';
            if (!definitions.empty()) {
                std::string line = "D";
                for (const std::string& name : definitions) {
                    auto found = labels.find(name);
                    if (found == labels.end()) throw std::runtime_error("EXTDEF symbol not found in section: " + name);
                    line += nameField(name) + paddedHex(found->second, 6);
                }
                output << line << '\n';
            }
            if (!references.empty()) {
                std::string line = "R";
                for (const std::string& name : references) line += nameField(name);
                output << line << '\n';
            }
            std::stable_sort(bytes.begin(), bytes.end(), [](const ObjectBytes& a, const ObjectBytes& b){ return a.address < b.address; });
            size_t pos = 0;
            while (pos < bytes.size()) {
                const unsigned long recordStart = bytes[pos].address;
                unsigned long expected = recordStart;
                std::string text;
                int byteCount = 0;
                while (pos < bytes.size() && byteCount + static_cast<int>(bytes[pos].hex.size() / 2) <= 30 && bytes[pos].address == expected) {
                    const int size = static_cast<int>(bytes[pos].hex.size() / 2);
                    text += bytes[pos].hex;
                    byteCount += size;
                    expected += static_cast<unsigned long>(size);
                    ++pos;
                }
                output << "T" << paddedHex(recordStart, 6) << paddedHex(byteCount, 2) << text << '\n';
            }
            for (const std::string& modification : modifications) output << modification << '\n';
            output << "E";
            if (sectionNumber == 0) output << paddedHex(start, 6);
            output << '\n';
        }
        if (!output) throw std::runtime_error("Failed while writing object-code file: " + outputPath);
        std::cout << "Wrote object code to " << outputPath << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Pass 2 failed: " << error.what() << '\n';
        return 1;
    }
}
