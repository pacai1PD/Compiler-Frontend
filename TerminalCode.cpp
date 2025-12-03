// TerminalCode.cpp
#include "TerminalCode.h"

// 修改构造函数，接收 ExpressionAnalyzer 对象的引用
CodeGenerator::CodeGenerator(const ExpressionAnalyzer& analyzer)
    : analyzer(analyzer) {
}

void CodeGenerator::readQuadsFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "无法打开四元式文件 " << filename << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        // 去除括号
        size_t start = line.find('(');
        size_t end = line.find(')');
        if (start == std::string::npos || end == std::string::npos) continue;

        std::string content = line.substr(start + 1, end - start - 1);

        std::vector<std::string> tokens;
        std::string token;
        size_t pos = 0;
        while (pos < content.length()) {
            if (content[pos] == ',') {
                tokens.push_back(token);
                token.clear();
            }
            else {
                token += content[pos];
            }
            pos++;
        }
        tokens.push_back(token);

        // 确保有四个参数
        while (tokens.size() < 4) {
            tokens.push_back("_");
        }

        std::string op = tokens[0];
        std::string arg1 = tokens[1];
        std::string arg2 = tokens[2];
        std::string result = tokens[3];

        // 去除参数前后的空格
        arg1.erase(0, arg1.find_first_not_of(" \t"));
        arg1.erase(arg1.find_last_not_of(" \t") + 1);
        arg2.erase(0, arg2.find_first_not_of(" \t"));
        arg2.erase(arg2.find_last_not_of(" \t") + 1);
        result.erase(0, result.find_first_not_of(" \t"));
        result.erase(result.find_last_not_of(" \t") + 1);

        Quadruple quad(op, arg1, arg2, result);
        quads.push_back(quad);
    }
    file.close();
    std::cout << "成功读取 " << quads.size() << " 个四元式" << std::endl;
}

// 生成汇编代码
void CodeGenerator::generateAssemblyCode(const std::string& outputFile) {
    std::ofstream outFile(outputFile);  // 打开指定文件写入汇编代码
    if (!outFile.is_open()) {
        std::cerr << "无法打开汇编代码文件 " << outputFile << std::endl;
        return;
    }

    emitDataSegment(outFile);
    emitStackSegment(outFile);
    emitCodeSegmentStart(outFile);

    // 遍历四元式，生成相应的汇编指令
    for (const auto& quad : quads) {
        switch (getQuadType(quad.op)) {
        case FUNCTION:
            emitFunctionStart(quad.arg1, outFile);
            break;
        case LABEL:
            emitLabel(quad.arg1, outFile);
            break;
        case PARAM:
            emitParamDeclaration(quad.arg1, outFile);
            break;
        case ARG:
            emitArgumentPassing(quad.arg1, quad.result, outFile);
            break;
        case ADD:
            emitArithmeticOperation("ADD", quad.arg1, quad.arg2, quad.result, outFile);
            break;
        case SUB:
            emitArithmeticOperation("SUB", quad.arg1, quad.arg2, quad.result, outFile);
            break;
        case MUL:
            emitArithmeticOperation("MUL", quad.arg1, quad.arg2, quad.result, outFile);
            break;
        case DIV:
            emitArithmeticOperation("DIV", quad.arg1, quad.arg2, quad.result, outFile);
            break;
        case ASSIGN:
            emitAssignment(quad.arg1, quad.result, outFile);
            break;
        case RET:
            emitReturnStatement(quad.arg1, outFile);
            break;
        case JMP:
            emitJump(quad.arg1, outFile);
            break;
        case JNZ:
            emitJumpIfTrue(quad.arg1, quad.arg2, outFile);
            break;
        case JZ:
            emitJumpIfFalse(quad.arg1, quad.arg2, outFile);
            break;
        case CALL:
            emitFunctionCall(quad.arg1, outFile);
            break;
        case ARRAY_ADDR:
            emitArrayAddress(quad.arg1, quad.arg2, quad.result, outFile);
            break;
        case INIT_ARRAY:
            emitArrayInitialization(quad.arg1, quad.arg2, outFile);
            break;
        case INIT_LIST:
            emitListInitialization(quad.arg1, outFile);
            break;
        case ADD_TO_LIST:
            emitAddToList(quad.arg1, quad.arg2, outFile);
            break;
        case LT:
        case GT:
        case EQ:
        case AND:
        case OR:
        case LE:
        case GE:
        case NOT:
        case NEQ:
            emitLogicalOperation(quad.op, quad.arg1, quad.arg2, quad.result, outFile);
            break;
        default:
            outFile << "; 未知操作: " << quad.op << std::endl;
            break;
        }
    }
    emitFunctionEnd(outFile);
    emitCodeSegmentEnd(outFile);

    outFile.close();
    std::cout << "目标代码已成功生成到 " << outputFile << std::endl;
}

// 获取四元式操作类型
CodeGenerator::QuadType CodeGenerator::getQuadType(const std::string& op) const {
    static const std::unordered_map<std::string, QuadType> opMap = {
        // 算术运算
        {"+", ADD},
        {"-", SUB},
        {"*", MUL},
        {"/", DIV},

        // 赋值运算
        {"=", ASSIGN},

        // 跳转指令
        {"JMP", JMP},
        {"JZ", JZ},
        {"JNZ", JNZ},  // JNZ (Jump if Not Zero) 对应 JUMP_IF_TRUE

        // 函数调用指令
        {"CALL", CALL},

        // 数组操作指令
        {"ARRAY_ADDR", ARRAY_ADDR},
        {"INIT_ARRAY", INIT_ARRAY},

        // 列表操作指令
        {"INIT_LIST", INIT_LIST},
        {"ADD_TO_LIST", ADD_TO_LIST},

        // 函数和标签指令
        {"FUNCTION", FUNCTION},
        {"LABEL", LABEL},
        {"PARAM", PARAM},
        {"ARG", ARG},

        // 返回指令
        {"RET", RET},

        // 逻辑运算
        {"<", LT},
        {">", GT},
        {"==", EQ},
        {"&&", AND},
        {"||", OR},
        {"<=", LE},
        {">=", GE},
        {"!", NOT},
        {"!=", NEQ}
    };
    return opMap.count(op) ? opMap.at(op) : UNKNOWN;
}

// 生成数据段
void CodeGenerator::emitDataSegment(std::ofstream& outFile) const {
    outFile << "DATAS SEGMENT" << std::endl;
    // 使用 ExpressionAnalyzer 的 symbolVector 生成数据段
    for (const auto& entry : analyzer.symbolVector) {
        outFile << "  " << entry.name << " DB ?" << std::endl;
    }
    outFile << "DATAS ENDS" << std::endl;
}

// 生成栈段
void CodeGenerator::emitStackSegment(std::ofstream& outFile) const {
    outFile << "STACKS SEGMENT" << std::endl;
    outFile << "  STK DB 20 DUP (0)" << std::endl;
    outFile << "STACKS ENDS" << std::endl;
}

// 生成代码段开始
void CodeGenerator::emitCodeSegmentStart(std::ofstream& outFile) const {
    outFile << "CODES SEGMENT" << std::endl;
    outFile << "  ASSUME CS:CODES,DS:DATAS,SS:STACKS" << std::endl;
    outFile << "START:" << std::endl;
    outFile << "  MOV AX,DATAS" << std::endl;
    outFile << "  MOV DS,AX" << std::endl;
    outFile << "  MOV SP,BP" << std::endl;
}

// 生成函数开始
void CodeGenerator::emitFunctionStart(const std::string& funcName, std::ofstream& outFile) const {
    outFile << funcName << " PROC NEAR" << std::endl;
}

// 生成标签
void CodeGenerator::emitLabel(const std::string& label, std::ofstream& outFile) const {
    outFile << label << ":" << std::endl;
}

// 生成参数声明
void CodeGenerator::emitParamDeclaration(const std::string& paramName, std::ofstream& outFile) const {
    // 使用 ExpressionAnalyzer 的 symbolVector 查找参数信息
    for (const auto& entry : analyzer.symbolVector) {
        if (entry.name == paramName) {
            outFile << "; 参数声明: " << paramName << " (" << entry.type << ")" << std::endl;
            break;
        }
    }
}

// 生成参数传递
void CodeGenerator::emitArgumentPassing(const std::string& src, const std::string& dest, std::ofstream& outFile) const {
    outFile << "  MOV AL,SS:[BP]" << std::endl;
    outFile << "  MOV [" << dest << "],AL" << std::endl;
}

// 生成算术运算
void CodeGenerator::emitArithmeticOperation(const std::string& op, const std::string& arg1, const std::string& arg2, const std::string& result, std::ofstream& outFile) const {
    outFile << "  MOV AL,[" << arg1 << "]" << endl;
    outFile << "  " << op << " AL,[" << arg2 << "]" << endl;
    outFile << "  MOV [" << result << "],AL" << endl;
}

// 生成赋值操作
void CodeGenerator::emitAssignment(const std::string& src, const std::string& dest, std::ofstream& outFile) const {
    outFile << "  MOV AL,[" << src << "]" << endl;
    outFile << "  MOV [" << dest << "],AL" << endl;
}

// 生成返回语句
void CodeGenerator::emitReturnStatement(const std::string& value, std::ofstream& outFile) const {
    outFile << "  MOV AL,[" << value << "]" << endl;
    outFile << "  RET" << endl;
}

// 生成函数结束
void CodeGenerator::emitFunctionEnd(std::ofstream& outFile) const {
    outFile << "  MOV AH,4CH" << endl;
    outFile << "  INT 21H" << endl;
}

// 生成代码段结束
void CodeGenerator::emitCodeSegmentEnd(std::ofstream& outFile) const {
    outFile << "CODES ENDS" << endl;
    outFile << "  END START" << endl;
}

// 生成跳转指令
void CodeGenerator::emitJump(const std::string& label, std::ofstream& outFile) const {
    outFile << "  JMP " << label << endl;
}

// 生成条件跳转指令（条件为真时跳转）
void CodeGenerator::emitJumpIfTrue(const std::string& condition, const std::string& label, std::ofstream& outFile) const {
    outFile << "  MOV AL,[" << condition << "]" << endl;
    outFile << "  CMP AL,0" << endl;
    outFile << "  JNE " << label << endl;
}

// 生成条件跳转指令（条件为假时跳转）
void CodeGenerator::emitJumpIfFalse(const std::string& condition, const std::string& label, std::ofstream& outFile) const {
    outFile << "  MOV AL,[" << condition << "]" << endl;
    outFile << "  CMP AL,0" << endl;
    outFile << "  JE " << label << endl;
}

// 生成函数调用指令
void CodeGenerator::emitFunctionCall(const std::string& funcName, std::ofstream& outFile) const {
    outFile << "  CALL " << funcName << endl;
}

// 生成数组地址计算指令
void CodeGenerator::emitArrayAddress(const std::string& arrayName, const std::string& index, const std::string& result, std::ofstream& outFile) const {
    outFile << "  MOV AL,[" << index << "]" << endl;
    outFile << "  MOV BL,4" << endl; // 假设每个元素4字节
    outFile << "  MUL BL" << endl;
    outFile << "  MOV CX,OFFSET " << arrayName << endl;
    outFile << "  ADD CX,AX" << endl;
    outFile << "  MOV [" << result << "],CX" << endl;
}

// 生成数组初始化指令
void CodeGenerator::emitArrayInitialization(const std::string& arrayName, const std::string& size, std::ofstream& outFile) const {
    outFile << "  MOV CX," << size << endl;
    outFile << "  MOV SI,OFFSET " << arrayName << endl;
    outFile << "INIT_LOOP:" << endl;
    outFile << "  MOV BYTE PTR [SI],0" << endl;
    outFile << "  INC SI" << endl;
    outFile << "  LOOP INIT_LOOP" << endl;
}

// 生成列表初始化指令
void CodeGenerator::emitListInitialization(const std::string& listName, std::ofstream& outFile) const {
    outFile << "  MOV [" << listName << "],0" << endl; // 列表初始化为0
}

// 生成添加元素到列表指令
void CodeGenerator::emitAddToList(const std::string& value, const std::string& listName, std::ofstream& outFile) const {
    outFile << "  MOV AL,[" << value << "]" << endl;
    outFile << "  MOV SI,[" << listName << "]" << endl;
    outFile << "  MOV [SI],AL" << endl;
    outFile << "  ADD [" << listName << "],1" << endl;
}

// 生成逻辑运算指令
void CodeGenerator::emitLogicalOperation(const std::string& op, const std::string& arg1, const std::string& arg2, const std::string& result, std::ofstream& outFile) const {
    outFile << "  MOV AL,[" << arg1 << "]" << endl;
    if (!arg2.empty()) {
        outFile << "  MOV BL,[" << arg2 << "]" << endl;
    }

    if (op == "<") {
        outFile << "  CMP AL,BL" << endl;
        outFile << "  MOV [" << result << "],0" << endl;
        outFile << "  JL SET_TRUE" << endl;
        outFile << "  JMP END_LOGIC" << endl;
        outFile << "SET_TRUE:" << endl;
        outFile << "  MOV [" << result << "],1" << endl;
        outFile << "END_LOGIC:" << endl;
    }
    else if (op == ">") {
        outFile << "  CMP AL,BL" << endl;
        outFile << "  MOV [" << result << "],0" << endl;
        outFile << "  JG SET_TRUE" << endl;
        outFile << "  JMP END_LOGIC" << endl;
        outFile << "SET_TRUE:" << endl;
        outFile << "  MOV [" << result << "],1" << endl;
        outFile << "END_LOGIC:" << endl;
    }
    else if (op == "==") {
        outFile << "  CMP AL,BL" << endl;
        outFile << "  MOV [" << result << "],0" << endl;
        outFile << "  JE SET_TRUE" << endl;
        outFile << "  JMP END_LOGIC" << endl;
        outFile << "SET_TRUE:" << endl;
        outFile << "  MOV [" << result << "],1" << endl;
        outFile << "END_LOGIC:" << endl;
    }
    else if (op == "&&") {
        outFile << "  AND AL,BL" << endl;
        outFile << "  MOV [" << result << "],AL" << endl;
    }
    else if (op == "||") {
        outFile << "  OR AL,BL" << endl;
        outFile << "  MOV [" << result << "],AL" << endl;
    }
    else if (op == "<=") {
        outFile << "  CMP AL,BL" << endl;
        outFile << "  MOV [" << result << "],0" << endl;
        outFile << "  JLE SET_TRUE" << endl;
        outFile << "  JMP END_LOGIC" << endl;
        outFile << "SET_TRUE:" << endl;
        outFile << "  MOV [" << result << "],1" << endl;
        outFile << "END_LOGIC:" << endl;
    }
    else if (op == ">=") {
        outFile << "  CMP AL,BL" << endl;
        outFile << "  MOV [" << result << "],0" << endl;
        outFile << "  JGE SET_TRUE" << endl;
        outFile << "  JMP END_LOGIC" << endl;
        outFile << "SET_TRUE:" << endl;
        outFile << "  MOV [" << result << "],1" << endl;
        outFile << "END_LOGIC:" << endl;
    }
    else if (op == "!") {
        outFile << "  CMP AL,0" << endl;
        outFile << "  MOV [" << result << "],0" << endl;
        outFile << "  JE SET_TRUE" << endl;
        outFile << "  JMP END_LOGIC" << endl;
        outFile << "SET_TRUE:" << endl;
        outFile << "  MOV [" << result << "],1" << endl;
        outFile << "END_LOGIC:" << endl;
    }
    else if (op == "!=") {
        outFile << "  CMP AL,BL" << endl;
        outFile << "  MOV [" << result << "],0" << endl;
        outFile << "  JNE SET_TRUE" << endl;
        outFile << "  JMP END_LOGIC" << endl;
        outFile << "SET_TRUE:" << endl;
        outFile << "  MOV [" << result << "],1" << endl;
        outFile << "END_LOGIC:" << endl;
    }
}