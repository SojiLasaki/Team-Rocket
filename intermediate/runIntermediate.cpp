#include <iostream>
#include <vector>
#include <string>
#include <typeinfo>
#include <cctype>
#include <cmath>
#include <fstream>
#include <sstream>
#include <algorithm>

#include "helpers.h"
#include "../pass2/opcode_table.cpp"
#include "../path_helper.h"
#include <nlohmann/json.hpp>
// using namespace std;
using json = nlohmann::json;

void getUpperCaseString(std::string str)
{
}

std::unordered_map<std::string, std::string> symbolTable;



int runIntermediate(const std::string &sourcePath)
{

    std::string hex;
    std::string res;

    std::string locationCounter;
    std::string startAddress;
    // const std::string pass1FilePath = inputStem(sourcePath) + "_pass1.json"; 
    const std::string pass1FilePath = "old/pass1_output.json"; 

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

    for (int i = 0; i < vecEnd; i++)
    {


        if (i == 0){ 
        Instruction firstItem = readInstructions[0];
        std::string firstItemSym = readInstructions[0].opCode;
        std::transform(firstItemSym.begin(), firstItemSym.end(), firstItemSym.begin(), [](unsigned char c)
                    { return std::toupper(c); });
        if (firstItemSym == "START")
        {
            //Will need to decode this numeric to hex before storing globals
            startAddress = firstItem.operand;
            locationCounter = firstItem.operand;

        }
        else
        {
            locationCounter = "0";
            startAddress = "0";
        }
        }

        // 1.)Write Symbol and locctr to table
        if (readInstructions[i].symbol != ""){
            if (isSymbolUnique(readInstructions[i].symbol))
            {
                        std::cout << "Symbol: " << readInstructions[i].symbol << "Location Counter: " << locationCounter << std::endl;
                        std::cout << "****************************************************" << std::endl;
                        std::cout << std::endl;
                        std::cout << std::endl;
                        addSymbol(readInstructions[i].symbol, locationCounter);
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
                auto opCodeFormat = opcodeTable.find(readInstructions[i].opCode);

                std::string itemOpCode = readInstructions[i].opCode;
                std::transform(itemOpCode.begin(), itemOpCode.end(), itemOpCode.begin(), [](unsigned char c)
                { return std::toupper(c); });

                ByteBasedOpCode opCodeToEnum = itemOpCode == "RESW" ? ByteBasedOpCode::RESW : itemOpCode == "RESB" ? ByteBasedOpCode::RESB : ByteBasedOpCode::NEITHER;

                if (opCodeFormat != opcodeTable.end())
                {
                    if (readInstructions[i].symbol == ""){
                        //Assign Location since its doenst have symbol and we havent yet
                        readInstructions[i].locationCounter = locationCounter;
                    }
                    readInstructions[i].opCodeHexNumber = decodeNumericToHex(opCodeFormat->second.opcode);
                    readInstructions[i].format = opCodeFormat->second.format;
                    locationCounter = handleLocationCounterIncr(locationCounter, 3, opCodeToEnum);
                } 

                else if (opCodeToEnum != ByteBasedOpCode::NEITHER){
                    readInstructions[i].locationCounter = locationCounter;
                    locationCounter = handleLocationCounterIncr(locationCounter, 3, opCodeToEnum);
                }
            }
        // outPutItems.push_back(formattedInstruction);

        

    }


    //3.) Set Program Counter
    for (int i = 0; i < vecEnd; i++){
        Instruction nextItem = readInstructions[i + 1];
        readInstructions[i].programCounter = nextItem.locationCounter;
        //at the end last item program counter is end of program 
        if (i == vecEnd - 1){
            readInstructions[i].programCounter = locationCounter;
        }
    }

std::cout << "\n==================== SYMBOL TABLE ====================\n";
for (const auto& [symbol, address] : symbolTable) {
    std::cout << "  " << symbol << "  :  " << address << "\n";
}
std::cout << "======================================================\n\n";
    //4.) Calculate x,p,b,e and target feild
    for (int i = 0; i < vecEnd; i++) {
        ComputeAndUpdateInstructionAddressModes(readInstructions[i]);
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
