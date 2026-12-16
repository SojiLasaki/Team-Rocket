#include <iostream>
#include <string>
#include <typeinfo>
#include <cctype>
#include <cmath>
#include "helpers.h"
#include <variant>
#include <sstream>
#include <algorithm>
#include <fstream>
#include <charconv>
#include <string_view>
#include <system_error>

std::string decodeHexToNumeric(std::variant<std::string, int> hexValue) {

    std::string hexString;
    if (std::holds_alternative<int>(hexValue)) {
    hexString = std::to_string(std::get<int>(hexValue));
    } else {
        hexString = std::get<std::string>(hexValue);
    }

    if (hexString == "") {
        return "";
    }

    int end = hexString.size() - 1;
    int count = 0;
    for (int i = 0; i <= end; i++) {

        int exponent = end == 0 ? 0 : end - i;
        if (std::isalpha(hexString[i])) {
            int mult = decodeLetterHexToNumeric(hexString[i]);

            int powerResult = std::pow(16, exponent);

            count += (powerResult * mult);

        }
        else {
            char mult = hexString[i];
            int multInteger = mult - '0';

            

            int powerResult = std::pow(16, exponent);
            count += (powerResult * multInteger);

        }

    }

    return std::to_string(count);
}

int decodeLetterHexToNumeric( char letter) {

    if (std::to_string(letter) == "") {
        return 0;
    }

    char letterUpper = std::toupper(letter);
    switch (letterUpper) {
        case 'A': 
        return 10;

        case 'B':
        return 11;

        case 'C':
        return 12;

        case 'D':
        return 13;

        case 'E':
        return 14;
        
        case 'F':
        return 15;

        default:
        return 0;
    }

    return 0;
}


std::string decodeNumericToHex(int numericValue){

    std::string computedStr;
    std::stringstream ss;
    ss << std::hex << numericValue;
    computedStr = ss.str();
    return computedStr;
}

namespace { long assemblerBaseAddress = -1; }
void setAssemblerBase(long address) { assemblerBaseAddress = address; }
void clearAssemblerBase() { assemblerBaseAddress = -1; }
std::string computeTwoHexValues(std::variant<std::string, int> currentLocation, std::variant<std::string,int> increment, ArthmeticOperation operation){
    int currentLocationdDecoded = std::stoi(decodeHexToNumeric(currentLocation));
    int expressionDecoded = std::stoi(decodeHexToNumeric(increment));
    int computedValue;
    std::string computedStr;
    std::stringstream ss;

    switch (operation){

        case ADD:
        computedValue = currentLocationdDecoded + expressionDecoded;

        ss << std::hex << computedValue;
        computedStr = ss.str();
        return computedStr;

        case SUB :
        computedValue = currentLocationdDecoded - expressionDecoded;
        ss << std::hex << computedValue;
        computedStr = ss.str();
        return computedStr;

        case MULT: 
        computedValue = currentLocationdDecoded * expressionDecoded;
        ss << std::hex << computedValue;
        computedStr = ss.str();
        return computedStr;

        default:
        std::cout << "You Silly Rabbit This is an Invalid Operation You Cannot" << currentLocationdDecoded << " " << operation <<  " " << expressionDecoded;
            return "";
    }





}

std::string handleLocationCounterIncr(std::variant<std::string, int> currentLocation,
                                      std::variant<std::string, int> byteCount,
                                      ByteBasedOpCode) {
    // Both values are hexadecimal strings here; always add the byte count.
    return computeTwoHexValues(currentLocation, byteCount, ADD);
}

bool isSymbolUnique(std::string symbolName)
{
    auto symbol = symbolTable.find(symbolName);

    if (symbol != symbolTable.end())
    {
        std::cout << "Error Symbol: " << symbolName << " is not unique" << std::endl;
        return false;
    }
    else
    {
        return true;
    }
}

void addSymbol(std::string symbolName, std::string locationCounter)
{
    symbolTable.insert({symbolName, locationCounter});
    std::cout << "Symbol Added : " << symbolName << "Location Counter: " << locationCounter << std::endl;
                        std::cout << "****************************************************" << std::endl;
                        std::cout << std::endl;
}

void ComputeAndUpdateInstructionAddressModes(Instruction& item) {
        std::string opcodeName = item.opCode;
        std::transform(opcodeName.begin(), opcodeName.end(), opcodeName.begin(), [](unsigned char c)
                       { return std::toupper(c); });
        if (opcodeName == "RSUB" && item.format == 3 && item.operand.empty()) {
            item.n = 1;
            item.i = 1;
            item.x = item.b = item.p = item.e = 0;
            item.targetFeild = "0";
            return;
        }

        std::string symbol;

        //Case where format 2 instructions and 2 operands EX: ADDR S,X
        if (!item.operand.empty() && item.format == 2 && item.operand.find(",") != std::string::npos){
            int firstOperandIndex = item.operand.find(",");
            std::string firstOperand = item.operand.substr(0, firstOperandIndex);
            std::string secondOperand = item.operand.substr(firstOperandIndex + 1);

            //Insert First operand register value
            std::transform(firstOperand.begin(), firstOperand.end(), firstOperand.begin(), [](unsigned char c)
            { return std::toupper(c); });

            if (firstOperand == "A") {
                item.targetFeild = "0";
            } else if (firstOperand == "X") {
                item.targetFeild = "1";
            } else if (firstOperand == "L") {
                item.targetFeild = "2";
            } else if (firstOperand == "B") {
                item.targetFeild = "3";
            } else if (firstOperand == "S") {
                item.targetFeild = "4";
            } else if (firstOperand == "T") {
                item.targetFeild = "5";
            } else if (firstOperand == "F") {
                item.targetFeild = "6";
            } else if (firstOperand == "PC") {
                item.targetFeild = "8";
            } else if (firstOperand == "SW") {
                item.targetFeild = "9";
            }

            //Insert Second operand register value
            std::transform(secondOperand.begin(), secondOperand.end(), secondOperand.begin(), [](unsigned char c)
            { return std::toupper(c); });
            if (secondOperand == "A") {
                item.targetFeild += "0";
            } else if (secondOperand == "X") {
                item.targetFeild += "1";
            } else if (secondOperand == "L") {
                item.targetFeild += "2";
            } else if (secondOperand == "B") {
                item.targetFeild += "3";
            } else if (secondOperand == "S") {
                item.targetFeild += "4";
            } else if (secondOperand == "T") {
                item.targetFeild += "5";
            } else if (secondOperand == "F") {
                item.targetFeild += "6";
            } else if (secondOperand == "PC") {
                item.targetFeild += "8";
            } else if (secondOperand == "SW") {
                item.targetFeild += "9";
            }

            return;
        }



        //Case where format 2 instructions and 1 operand EX: TIXR T
        if (!item.operand.empty() && item.format == 2){    
            std::string operand = item.operand;
                std::transform(operand.begin(), operand.end(), operand.begin(), [](unsigned char c)
                { return std::toupper(c); });

                if (operand == "A") {
                    item.targetFeild += "00";
                } else if (operand == "X") {
                    item.targetFeild += "10";
                } else if (operand == "L") {
                    item.targetFeild += "20";
                } else if (operand == "B") {
                    item.targetFeild += "30";
                } else if (operand == "S") {
                    item.targetFeild += "40";
                } else if (operand == "T") {
                    item.targetFeild += "50";
                } else if (operand == "F") {
                    item.targetFeild += "60";
                } else if (operand == "PC") {
                    item.targetFeild += "80";
                } else if (operand == "SW") {
                    item.targetFeild += "90";
                }
                return;

        }
        auto trim = [](std::string value) {
            const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char ch) {
                return std::isspace(ch);
            });
            const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
                return std::isspace(ch);
            }).base();
            if (first >= last) return std::string();
            return std::string(first, last);
        };
        std::string address = trim(item.operand);
        const size_t comma = address.find(',');
        if (comma != std::string::npos) {
            const std::string base = trim(address.substr(0, comma));
            const std::string indexRegister = trim(address.substr(comma + 1));
            std::string normalizedRegister = indexRegister;
            std::transform(normalizedRegister.begin(), normalizedRegister.end(), normalizedRegister.begin(),
                           [](unsigned char c) { return std::toupper(c); });
            if (address.find(',', comma + 1) != std::string::npos ||
                base.empty() || normalizedRegister != "X") {
                item.errorFlag += "Invalid indexed operand: " + item.operand;
                return;
            }
            if (base.front() == '#' || base.front() == '@') {
                item.errorFlag += "Indexed addressing requires simple addressing: " + item.operand;
                return;
            }
            item.n = 1;
            item.i = 1;
            item.x = 1;
            computeInstructionXBPEandTA(item, base);
            return;
        }

        if (!address.empty() && address.front() == '#'){
            item.n = 0;
            item.i = 1;
            const std::string value = address.substr(1);
            try {
                size_t parsed = 0;
                long number = std::stol(value, &parsed, 0);
                if (parsed != value.size()) throw std::invalid_argument("trailing");
                std::ostringstream out; out << std::hex << number;
                item.targetFeild = out.str();
            } catch (...) {
                computeInstructionXBPEandTA(item, value);
                if (item.format == 4) item.e = 1;
            }
            return;

        }

        else if (!address.empty() && address.front() == '@'){
            item.n = 1;
            item.i = 0;
            symbol = address.substr(1);

            computeInstructionXBPEandTA(item, symbol);
        }

        //Handle indirect addressing of operand case
        else if ( item.symbol == "" && typeid(item.operand) == typeid(int)){
            item.n = 1;
            item.i = 1;
            
            computeInstructionXBPEandTA(item, item.symbol);
        }
        //handle 
        else {
            item.n = 1;
            item.i = 1;

            // if (item.operand !== ""){
                
            // }
            auto symbolType = tryParseIntOrString(address);

            // std::visit([](const auto &value) { std::cout << value; }, symbolType);
            // auto symbolType = tryParseIntOrString(item.operand);

std::cout << "\n\n"
          << "************************************************************\n"
          << "******************** OPERAND TYPE CHECK ********************\n"
          << "************************************************************\n"
          << "Original operand: \"" << address << "\"\n";

std::visit([](const auto& value) {
    using T = std::decay_t<decltype(value)>;

    std::cout << "Parsed value: \"" << value << "\"\n";

    if constexpr (std::is_same_v<T, int>) {
        std::cout << "Parsed type: int\n";
    } else {
        std::cout << "Parsed type: std::string\n";
    }
}, symbolType);

std::cout << "************************************************************\n"
          << "**************** END OPERAND TYPE CHECK ********************\n"
          << "************************************************************\n\n"
          << std::endl;
            if (std::holds_alternative<int>(symbolType)){
                return computeInstructionXBPEandTA(item, item.symbol);
            }
            else return computeInstructionXBPEandTA(item, address);
            // std::holds_alternative<int>(symbolType) ? computeInstructionXBPEandTA(item, item.symbol) : computeInstructionXBPEandTA(item, item.operand);
            // if ()
            // computeInstructionXBPEandTA(item, item.symbol);
    }

    return;
        }

conditionalType tryParseIntOrString(std::string input) {

    int value = 0;
    const auto* begin = input.data();
    const  auto* end = begin + input.size();

    auto [ptr, ec] = std::from_chars(begin, end, value);

    if (ec == std::errc{} && ptr == end){
        return value;
    }

    return std::string(input);
}

void computeInstructionXBPEandTA(Instruction& item, std::string symbol){
            std::string dispHex;
            int dispNumeric;
            std::string symbolLocation;
            // symbol.erase(std::remove(symbol.begin(), symbol.end(), ' '), symbol.end());

            if (symbol.size() > 1 && symbol[0] == '*') {
                try {
                    const long here = std::stol(decodeHexToNumeric(item.locationCounter));
                    const long delta = std::stol(symbol.substr(1), nullptr, 10);
                    const long target = here + delta;
                    std::ostringstream out; out << std::hex << target;
                    symbol = out.str();
                } catch (...) { item.errorFlag += "Invalid current-location expression: " + symbol; return; }
            }
            auto it = symbolTable.find(item.sectionName.empty() ? symbol : item.sectionName + "::" + symbol);
            if (it == symbolTable.end()) it = symbolTable.find(symbol);
            if (it == symbolTable.end() && symbol.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos) {
                it = symbolTable.end();
            }
            if (it != symbolTable.end() || symbol.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos) {
                symbolLocation = it != symbolTable.end() ? it->second : symbol;
                if (item.format == 4) {
                    item.b = 0;
                    item.p = 0;
                    item.e = 1;
                    item.targetFeild = symbolLocation;
                    return;
                }
                const long target = std::stol(decodeHexToNumeric(symbolLocation));
                const long pc = std::stol(decodeHexToNumeric(item.programCounter));
                const long displacement = target - pc;
                dispHex = decodeNumericToHex(static_cast<int>(displacement));
                dispNumeric = static_cast<int>(displacement);
                if (dispNumeric >= -2048 && dispNumeric <= 2047){
                    item.p = 1;
                    item.targetFeild = dispHex;
                }
                else if (item.format == 4) {
                    item.e = 1;
                    item.targetFeild = symbolLocation;
                } else if (assemblerBaseAddress >= 0 && target - assemblerBaseAddress >= 0 && target - assemblerBaseAddress <= 4095) {
                    item.b = 1;
                    item.targetFeild = decodeNumericToHex(static_cast<int>(target - assemblerBaseAddress));
                } else {
                    item.errorFlag += "Target is outside format 3 PC-relative range; use format 4 or BASE";
                }

            }
            else {
                if (item.format == 4) {
                    // External references are relocated by a linker. This
                    // assembler emits a zero addend for the external address.
                    item.b = item.p = 0;
                    item.e = 1;
                    item.targetFeild = "0";
                } else {
                    item.errorFlag += "Referenced an undefined symbol: " + symbol + "; ";
                }
                }
            return;
}


void WriteInstructionsToOutPutFile(std::string outputFileName, std::vector<Instruction> instructions){
    std::ofstream outputFile(outputFileName, std::ios::trunc);
    if (!outputFile.is_open()){
        std::cerr << "Error Could Not Write to Output File Named: " << outputFileName << std::endl;
        return;
    }

    int end = instructions.size();
    outputFile << "[";
    for (int i = 0; i < end; i++){
        std::string instructEnd = i == (end - 1) ?  "}\n" : "},";
        outputFile <<  "\n\t" <<"{\n\t\t\"symbol\" : \"" << instructions[i].symbol << "\",\n"
        << "\t\t\"opCode\" : \"" << instructions[i].opCode << "\", \n"
        << "\t\t\"opCodeHexNumber\" : \"" << instructions[i].opCodeHexNumber << "\", \n"
        << "\t\t\"operand\" : \"" << instructions[i].operand << "\", " << "\n"
        << "\t\t\"operandHexNumber\" : \"" << instructions[i].operandHexNumber << "\", \n"
        << "\t\t\"n\" : \"" << instructions[i].n << "\", \n"
        << "\t\t\"i\" : \"" << instructions[i].i << "\", \n"
        << "\t\t\"x\" : \"" << instructions[i].x << "\", \n"
        << "\t\t\"b\" : \"" << instructions[i].b << "\", \n"
        << "\t\t\"p\" : \"" << instructions[i].p << "\", \n"
        << "\t\t\"e\" : \"" << instructions[i].e << "\", \n" 
        << "\t\t\"locationCounter\" : \"" << instructions[i].locationCounter << "\", " << "\n"
        << "\t\t\"programCounter\" : \"" << instructions[i].programCounter << "\", " << "\n"
        << "\t\t\"targetFeild\" : \"" << instructions[i].targetFeild << "\", " << "\n"
        << "\t\t\"objectCode\" : \"" << instructions[i].objectCode << "\", " << "\n"
        << "\t\t\"format\" : \"" << instructions[i].format << "\", "<< "\n"
        << "\t\t\"ErrorFlag\" : \"" << instructions[i].errorFlag << "\", " << "\n"
        << "\t\t\"sectionName\" : \"" << instructions[i].sectionName << "\"\n\t" << instructEnd;
    }
    outputFile << "]";

    outputFile.close();
}

