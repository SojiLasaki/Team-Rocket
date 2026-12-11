#include <iostream>
#include <vector>
#include <string>
#include <typeinfo>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <unordered_map>

#include "helpers.h"
#include "../pass2/opcode_table.cpp"
#include "../path_helper.h"
#include "../pass2/pass2.h"
#include <nlohmann/json.hpp>
// using namespace std;
using json = nlohmann::json;

namespace {
std::string hexSize(unsigned long value) {
    std::ostringstream out;
    out << std::hex << value;
    return out.str();
}

unsigned long decimalCount(const std::string& text) {
    size_t parsed = 0;
    const unsigned long value = std::stoul(text, &parsed, 10);
    if (parsed != text.size()) throw std::runtime_error("Invalid storage size: " + text);
    return value;
}
}

void getUpperCaseString(std::string str)
{
}

std::unordered_map<std::string, std::string> symbolTable;



int runIntermediate(const std::string &sourcePath)
{
    symbolTable.clear();

    std::string hex;
    std::string res;

    std::string locationCounter;
    std::string startAddress;
    const std::string pass1FilePath = inputStem(sourcePath) + "_pass1.json"; 
    // const std::string pass1FilePath = "old/pass1_output.json"; 

    std::cout << pass1FilePath << "found" << std::endl;
    std::ifstream file(pass1FilePath);

    if (!file.is_open()){
        std::cerr <<" Error Reading Pass 1 File";
    }

    std::vector<Instruction> readInstructions;
    try {
    json fileData = json::parse(file);

        for (const json&  line : fileData){
        std::string readSymbol          = line.value("symbol", "");
        std::string readOpCode          = line.value("opCode", "");
        std::string readOpCodeHexNumber = line.value("opCodeHexNumber", "");
        std::string readOperand         = line.value("operand", "");
        std::string operandHexNumber    = line.value("operandHexNumber", "");

        int readN = std::stoi(line.value("n", "0"));
        int readI = std::stoi(line.value("i", "0"));
        int readX = std::stoi(line.value("x", "0"));
        int readB = std::stoi(line.value("b", "0"));
        int readP = std::stoi(line.value("p", "0"));
        int readE = std::stoi(line.value("e", "0"));

        std::string readLocationCounter = line.value("locationCounter", "");
        std::string readProgramCounter  = line.value("programCounter", "");
        std::string readTargetFeild     = line.value("targetFeild", "");
        std::string readObjectCode      = line.value("objectCode", "");
        int readFormat                  = std::stoi(line.value("format", "0"));
        Instruction readInstruction =  Instruction{
                    readSymbol,
                    readOpCode,
                    readOpCodeHexNumber,
                    readOperand,
                    operandHexNumber,
                    readN,
                    readI,
                    readX,
                    readB,
                    readP,
                    readE,
                    readLocationCounter,
                    readProgramCounter,
                    readTargetFeild,
                    readObjectCode,
                    readFormat
                };
        readInstructions.push_back(readInstruction);
        
    }
    }
    catch (const json::parse_error& e){
        std::cerr << "JSON Parse Error: " << e.what() << std::endl;

    }
    file.close();

    // Turn each referenced SIC/XE literal into a synthetic BYTE record at its
    // LTORG/END pool. Keeping this in the intermediate stream makes locations
    // and text records account for literal bytes just like ordinary data.
    std::unordered_map<std::string, std::string> literalNames;
    std::vector<std::string> pendingLiterals;
    std::vector<Instruction> withLiterals;
    int literalId = 0;
    for (Instruction item : readInstructions) {
        if (item.operand.size() > 1 && item.operand.front() == '=') {
            auto inserted = literalNames.emplace(item.operand, "__LITERAL_" + std::to_string(literalId));
            if (inserted.second) { ++literalId; pendingLiterals.push_back(item.operand); }
            item.operand = inserted.first->second;
        }
        std::string directive = item.opCode;
        std::transform(directive.begin(), directive.end(), directive.begin(), [](unsigned char c){ return std::toupper(c); });
        bool flushPool = directive == "LTORG" || directive == "END";
        if (directive == "RESB") {
            try { flushPool = flushPool || std::stoul(item.operand) >= 2048; } catch (...) {}
        }
        if (flushPool) {
            for (const std::string& original : pendingLiterals) {
                Instruction data{};
                data.symbol = literalNames.at(original);
                data.opCode = "BYTE";
                data.operand = original.substr(1);
                withLiterals.push_back(data);
            }
            pendingLiterals.clear();
        }
        withLiterals.push_back(item);
    }
    readInstructions.swap(withLiterals);


    int count3 = 0;
    for (Instruction item : readInstructions)
    {
        std::cout << std::endl;
        std::cout << std::endl;
        std::cout << std::endl;
        std::cout << "---------------------------------------" << std::endl;
        std::cout << "Item Count " << count3 << std::endl;
        std::cout << "symbol: " << item.symbol << std::endl;
        std::cout << "opCode: " << item.opCode << std::endl;
        std::cout << "opCodeHexNumber: " << item.opCodeHexNumber << std::endl;
        std::cout << "operand: " << item.operand << std::endl;
        std::cout << "operandHexNumber: " << item.operandHexNumber << std::endl;
        std::cout << "n: " << item.n << std::endl;
        std::cout << "i: " << item.i << std::endl;
        std::cout << "x: " << item.x << std::endl;
        std::cout << "b: " << item.b << std::endl;
        std::cout << "p: " << item.p << std::endl;
        std::cout << "e: " << item.e << std::endl;
        std::cout << "locationCounter: " << item.locationCounter << std::endl;
        std::cout << "programCounter: " << item.programCounter << std::endl;
        std::cout << "targetFeild: " << item.targetFeild << std::endl;
        std::cout << "objectCode: " << item.objectCode << std::endl;
        std::cout << "format: " << item.format << std::endl;
        std::cout << "ErrorFlag: " << item.errorFlag << std::endl;
        std::cout << std::endl;
        std::cout << std::endl;
        ++count3;

        std::cout << "&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&" << std::endl;
        std::cout << std::endl;
        std::cout << std::endl;
    }


    std::vector<Instruction> outPutItems;
    int vecEnd = readInstructions.size();
    std::unordered_map<std::string, std::string> blockCounters;
    std::unordered_map<std::string, std::string> blockSections;
    std::unordered_map<std::string, std::string> symbolBlocks;
    std::vector<std::string> blockOrder;
    std::vector<std::string> itemBlocks(readInstructions.size());
    std::vector<std::string> itemSections(readInstructions.size());
    std::string currentBlock;
    std::string currentSection;
    std::string firstSection;
    auto blockKey = [](const std::string& section, const std::string& block) { return section + "\x1f" + block; };
    auto numericHex = [](const std::string& value) { return std::stoul(decodeHexToNumeric(value.empty() ? std::string("0") : value)); };
    auto hexAddress = [](unsigned long address) { std::ostringstream out; out << std::hex << address; return out.str(); };

    for (int i = 0; i < vecEnd; i++)
    {


        if (i == 0){ 
        Instruction firstItem = readInstructions[0];
        std::string firstItemSym = readInstructions[0].opCode;
        std::transform(firstItemSym.begin(), firstItemSym.end(), firstItemSym.begin(), [](unsigned char c)
                    { return std::toupper(c); });
        if (firstItemSym == "START")
        {
            startAddress = firstItem.operand;
            locationCounter = firstItem.operand;
            currentSection = firstItem.symbol.empty() ? "NONAME" : firstItem.symbol;

        }
        else
        {
            locationCounter = "0";
            startAddress = "0";
            currentSection = firstItem.symbol.empty() ? "NONAME" : firstItem.symbol;
        }
        firstSection = currentSection;
        const std::string key = blockKey(currentSection, "");
        blockCounters[key] = locationCounter;
        blockSections[key] = currentSection;
        blockOrder.push_back(key);
        }

        std::string rowOp = readInstructions[i].opCode;
        std::transform(rowOp.begin(), rowOp.end(), rowOp.begin(), [](unsigned char c){ return std::toupper(c); });
        if (rowOp == "CSECT") {
            blockCounters[blockKey(currentSection, currentBlock)] = locationCounter;
            currentSection = readInstructions[i].symbol;
            currentBlock.clear();
            locationCounter = "0";
            const std::string key = blockKey(currentSection, currentBlock);
            blockCounters[key] = "0";
            blockSections[key] = currentSection;
            blockOrder.push_back(key);
            readInstructions[i].sectionName = currentSection;
            readInstructions[i].locationCounter = "0";
            itemSections[i] = currentSection;
            itemBlocks[i] = key;
            continue;
        }
        readInstructions[i].sectionName = currentSection;
        if (rowOp == "USE") {
            blockCounters[blockKey(currentSection, currentBlock)] = locationCounter;
            currentBlock = readInstructions[i].operand;
            const std::string key = blockKey(currentSection, currentBlock);
            if (blockCounters.find(key) == blockCounters.end()) {
                blockCounters[key] = currentSection == firstSection ? startAddress : "0";
                blockSections[key] = currentSection;
                blockOrder.push_back(key);
            }
            locationCounter = blockCounters[key];
            readInstructions[i].locationCounter = locationCounter;
            itemSections[i] = currentSection;
            itemBlocks[i] = key;
            continue;
        }
        const std::string activeBlockKey = blockKey(currentSection, currentBlock);
        if (blockCounters.find(activeBlockKey) == blockCounters.end()) {
            blockCounters[activeBlockKey] = currentSection == firstSection ? startAddress : "0";
            blockSections[activeBlockKey] = currentSection;
            blockOrder.push_back(activeBlockKey);
        }
        itemSections[i] = currentSection;
        itemBlocks[i] = activeBlockKey;
        locationCounter = blockCounters[activeBlockKey];

        // 1.)Write Symbol and locctr to table
        std::string directiveName = readInstructions[i].opCode;
        std::transform(directiveName.begin(), directiveName.end(), directiveName.begin(), [](unsigned char c){ return std::toupper(c); });
        if (readInstructions[i].symbol != ""){
            const std::string qualified = currentSection + "::" + readInstructions[i].symbol;
            if (isSymbolUnique(qualified))
            {
                        std::cout << "Symbol: " << readInstructions[i].symbol << "Location Counter: " << locationCounter << std::endl;
                        std::cout << "****************************************************" << std::endl;
                        std::cout << std::endl;
                        std::cout << std::endl;
                        addSymbol(qualified, locationCounter);
                        symbolBlocks[qualified] = activeBlockKey;
                        readInstructions[i].locationCounter = locationCounter;
            }
            else
            {
                readInstructions[i].errorFlag = "Error Duplicated Symbol "  + readInstructions[i].symbol;
                continue;
            }
        }

        // 2.) Detetct OpCode
        if (readInstructions[i].opCode != "")
            {
                std::string itemOpCode = readInstructions[i].opCode;
                std::transform(itemOpCode.begin(), itemOpCode.end(), itemOpCode.begin(), [](unsigned char c)
                { return std::toupper(c); });
                const bool extended = !itemOpCode.empty() && itemOpCode.front() == '+';
                if (extended) itemOpCode.erase(itemOpCode.begin());
                auto opCodeFormat = opcodeTable.find(itemOpCode);

                ByteBasedOpCode opCodeToEnum = itemOpCode == "RESW" ? ByteBasedOpCode::RESW : itemOpCode == "RESB" ? ByteBasedOpCode::RESB : ByteBasedOpCode::NEITHER;

                if (opCodeFormat != opcodeTable.end())
                {
                    if (readInstructions[i].symbol == ""){
                        //Assign Location since its doenst have symbol and we havent yet
                        readInstructions[i].locationCounter = locationCounter;
                    }
                    readInstructions[i].opCodeHexNumber = decodeNumericToHex(opCodeFormat->second.opcode);
                    if (extended && opCodeFormat->second.format != 3) {
                        readInstructions[i].errorFlag = "Extended format is only valid for format 3 instructions";
                    }
                    readInstructions[i].format = extended ? 4 : opCodeFormat->second.format;
                    readInstructions[i].e = extended ? 1 : 0;
                    locationCounter = handleLocationCounterIncr(
                        locationCounter, hexSize(static_cast<unsigned long>(readInstructions[i].format)),
                        ByteBasedOpCode::NEITHER);
                } 

                else if (opCodeToEnum != ByteBasedOpCode::NEITHER){
                    readInstructions[i].locationCounter = locationCounter;
                    try {
                        const unsigned long count = decimalCount(readInstructions[i].operand);
                        const unsigned long bytes = opCodeToEnum == ByteBasedOpCode::RESW ? count * 3 : count;
                        locationCounter = handleLocationCounterIncr(
                            locationCounter, hexSize(bytes), ByteBasedOpCode::NEITHER);
                    } catch (const std::exception& error) {
                        readInstructions[i].errorFlag = error.what();
                    }
                }
                else if (itemOpCode == "BYTE" || itemOpCode == "WORD") {
                    readInstructions[i].locationCounter = locationCounter;
                    unsigned long bytes = 3;
                    if (itemOpCode == "BYTE") {
                        const std::string& value = readInstructions[i].operand;
                        if (value.size() >= 3 && (value[0] == 'C' || value[0] == 'c') && value[1] == '\'') bytes = value.size() - 3;
                        else if (value.size() >= 3 && (value[0] == 'X' || value[0] == 'x') && value[1] == '\'') bytes = (value.size() - 3) / 2;
                        else readInstructions[i].errorFlag = "Invalid BYTE constant: " + value;
                    }
                    readInstructions[i].format = 0;
                    locationCounter = handleLocationCounterIncr(locationCounter, hexSize(bytes), ByteBasedOpCode::NEITHER);
                }
                else if (itemOpCode == "EQU") {
                    readInstructions[i].locationCounter = locationCounter;
                }
                else if (itemOpCode == "USE" || itemOpCode == "BASE" || itemOpCode == "NOBASE" ||
                         itemOpCode == "LTORG" || itemOpCode == "EXTDEF" || itemOpCode == "EXTREF" ||
                         itemOpCode == "CSECT" || itemOpCode == "START" || itemOpCode == "END") {
                    readInstructions[i].locationCounter = locationCounter;
                }
            }
        blockCounters[activeBlockKey] = locationCounter;
        // outPutItems.push_back(formattedInstruction);

        

    }

    // Lay out USE blocks in first-use order and relocate symbols/records.
    std::unordered_map<std::string, unsigned long> blockOffsets;
    std::unordered_map<std::string, unsigned long> nextBlockBySection;
    std::unordered_map<std::string, unsigned long> sectionStarts;
    for (const std::string& key : blockOrder) {
        const std::string& section = blockSections.at(key);
        const unsigned long begin = section == firstSection ? numericHex(startAddress) : 0;
        if (!sectionStarts.count(section)) {
            sectionStarts[section] = begin;
            nextBlockBySection[section] = begin;
        }
        blockOffsets[key] = nextBlockBySection[section];
        const unsigned long end = numericHex(blockCounters.at(key));
        if (end >= begin) nextBlockBySection[section] += end - begin;
    }
    for (size_t i = 0; i < readInstructions.size(); ++i) {
        const unsigned long local = numericHex(readInstructions[i].locationCounter);
        readInstructions[i].locationCounter = hexAddress(blockOffsets[itemBlocks[i]] + local - sectionStarts[itemSections[i]]);
        const auto symbol = symbolBlocks.find(itemSections[i] + "::" + readInstructions[i].symbol);
        if (symbol != symbolBlocks.end()) symbolTable[itemSections[i] + "::" + readInstructions[i].symbol] = readInstructions[i].locationCounter;
    }

    // Resolve EQU expressions after labels have been collected.
    for (const Instruction& item : readInstructions) {
        std::string op = item.opCode;
        std::transform(op.begin(), op.end(), op.begin(), [](unsigned char c){ return std::toupper(c); });
        if (op != "EQU" || item.symbol.empty()) continue;
        try {
            const std::string qualified = item.sectionName + "::" + item.symbol;
            auto resolve = [&](const std::string& name) -> const std::string& {
                auto local = symbolTable.find(item.sectionName + "::" + name);
                if (local != symbolTable.end()) return local->second;
                return symbolTable.at(name);
            };
            if (item.operand == "*") symbolTable[qualified] = item.locationCounter;
            else {
                const size_t minus = item.operand.find('-');
                const size_t plus = item.operand.find('+');
                const size_t split = minus != std::string::npos ? minus : plus;
                if (split == std::string::npos) symbolTable[qualified] = resolve(item.operand);
                else {
                    const unsigned long left = std::stoul(resolve(item.operand.substr(0, split)), nullptr, 16);
                    const unsigned long right = std::stoul(resolve(item.operand.substr(split + 1)), nullptr, 16);
                    const long value = item.operand[split] == '-' ? static_cast<long>(left) - static_cast<long>(right) : static_cast<long>(left) + static_cast<long>(right);
                    std::ostringstream out; out << std::hex << value; symbolTable[qualified] = out.str();
                }
            }
        } catch (...) { /* Pass 2 will report unresolved expressions clearly. */ }
    }


    //3.) Set Program Counter
    for (int i = 0; i < vecEnd; i++){
        readInstructions[i].programCounter = hexAddress(numericHex(readInstructions[i].locationCounter) + static_cast<unsigned long>(readInstructions[i].format));
    }

std::cout << "\n==================== SYMBOL TABLE ====================\n";
for (const auto& [symbol, address] : symbolTable) {
    std::cout << "  " << symbol << "  :  " << address << "\n";
}
std::cout << "======================================================\n\n";
    //4.) Calculate x,p,b,e and target feild
    for (int i = 0; i < vecEnd; i++) {
        Instruction& item = readInstructions[i];
        std::string dataOp = item.opCode;
        std::transform(dataOp.begin(), dataOp.end(), dataOp.begin(), [](unsigned char c){ return std::toupper(c); });
        if (dataOp == "BYTE") {
            const std::string value = item.operand;
            if (value.size() >= 3 && (value[0] == 'C' || value[0] == 'c') && value[1] == '\'') {
                std::ostringstream encoded;
                for (size_t j = 2; j + 1 < value.size(); ++j)
                    encoded << std::uppercase << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(static_cast<unsigned char>(value[j]));
                item.objectCode = encoded.str();
            } else if (value.size() >= 3 && (value[0] == 'X' || value[0] == 'x') && value[1] == '\'') {
                item.objectCode = value.substr(2, value.size() - 3);
                std::transform(item.objectCode.begin(), item.objectCode.end(), item.objectCode.begin(), [](unsigned char c){ return std::toupper(c); });
                if (item.objectCode.size() % 2) item.errorFlag += "Hex BYTE constant must contain complete bytes";
            }
            continue;
        }
        if (dataOp == "WORD") {
            try {
                long value = 0;
                auto symbolValue = [&](const std::string& name) -> long {
                    auto found = symbolTable.find(item.sectionName + "::" + name);
                    if (found == symbolTable.end()) found = symbolTable.find(name);
                    if (found == symbolTable.end()) throw std::out_of_range("external symbol");
                    return std::stol(found->second, nullptr, 16);
                };
                size_t parsed = 0;
                try { value = std::stol(item.operand, &parsed, 0); }
                catch (...) { parsed = 0; }
                if (parsed != item.operand.size()) {
                    const size_t minus = item.operand.find('-');
                    const size_t plus = item.operand.find('+');
                    const size_t split = minus != std::string::npos ? minus : plus;
                    if (split == std::string::npos) value = symbolValue(item.operand);
                    else {
                        try {
                            const long left = symbolValue(item.operand.substr(0, split));
                            const long right = symbolValue(item.operand.substr(split + 1));
                            value = item.operand[split] == '-' ? left - right : left + right;
                        } catch (...) {
                            // External terms are represented by zero here and
                            // completed with M records in Pass 2.
                            value = 0;
                        }
                    }
                }
                std::ostringstream encoded; encoded << std::uppercase << std::hex << std::setw(6) << std::setfill('0') << (value & 0xFFFFFFL);
                item.objectCode = encoded.str();
            } catch (...) { item.errorFlag += "Invalid WORD expression: " + item.operand; }
            continue;
        }
        if (dataOp == "BASE") {
            auto base = symbolTable.find(item.sectionName + "::" + item.operand);
            if (base == symbolTable.end()) base = symbolTable.find(item.operand);
            if (base != symbolTable.end()) setAssemblerBase(std::stol(decodeHexToNumeric(base->second)));
            continue;
        }
        if (dataOp == "NOBASE" || dataOp == "CSECT") { clearAssemblerBase(); continue; }
        if (item.format == 0) continue;
        ComputeAndUpdateInstructionAddressModes(item);
        if (item.format > 0) {
            try {
                item.objectCode = encodeObjectCode(
                    item.opCodeHexNumber, item.format,
                    item.n, item.i, item.x, item.b, item.p, item.e,
                    item.targetFeild);
            } catch (const std::exception& error) {
                item.errorFlag += error.what();
                item.objectCode.clear();
            }
        } else {
            item.objectCode.clear();
        }
    }


    int count = 0;
    for (Instruction item : readInstructions)
    {
        std::cout << std::endl;
        std::cout << std::endl;
        std::cout << std::endl;
        std::cout << "---------------------------------------" << std::endl;
        std::cout << "Item Count " << count << std::endl;
        std::cout << "symbol: " << item.symbol << std::endl;
        std::cout << "opCode: " << item.opCode << std::endl;
        std::cout << "opCodeHexNumber: " << item.opCodeHexNumber << std::endl;
        std::cout << "operand: " << item.operand << std::endl;
        std::cout << "operandHexNumber: " << item.operandHexNumber << std::endl;
        std::cout << "n: " << item.n << std::endl;
        std::cout << "i: " << item.i << std::endl;
        std::cout << "x: " << item.x << std::endl;
        std::cout << "b: " << item.b << std::endl;
        std::cout << "p: " << item.p << std::endl;
        std::cout << "e: " << item.e << std::endl;
        std::cout << "locationCounter: " << item.locationCounter << std::endl;
        std::cout << "programCounter: " << item.programCounter << std::endl;
        std::cout << "targetFeild: " << item.targetFeild << std::endl;
        std::cout << "objectCode: " << item.objectCode << std::endl;
        std::cout << "format: " << item.format << std::endl;
        std::cout << "ErrorFlag: " << item.errorFlag << std::endl;
        std::cout << std::endl;
        std::cout << std::endl;
        ++count;
    }
    
        WriteInstructionsToOutPutFile(inputStem(sourcePath) + "_intermediate.json", readInstructions);
        // WriteInstructionsToOutPutFile("basics_pass1_intermediate.json", readInstructions);
    return 0;
}
