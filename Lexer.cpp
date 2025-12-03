#include "Lexer.h"

Token::Type Token::getType() const {
    return type;
}
string Token::getValue() const {
    return value;
}
size_t Token::getLine() const {
    return line;
}
size_t Token::getColumn() const {
    return column;
}

Lexer::Lexer(const string& source)
    : source(source) {
}

vector<Token> Lexer::tokenize() {
    vector<Token> tokens;
    while (pos < source.size()) {
        char current = source[pos];
        if (isspace(current)) {
            skipWhitespace();
        }
        else if (current == '/' && peek() == '/') {
            skipComment();
        }
        else if (current == '/' && peek() == '*') {
            skipMultiLineComment();
        }
        else if (current == '#') {
            advance(); // 跳过 #
            if (pos < source.size() && isdigit(source[pos])) {
                tokens.push_back(handlePPNumber());
            }
            else if (source[pos] == '<') {
                tokens.push_back(handleHeaderName());
            }
            else if (source[pos] == '\"') {
                tokens.push_back(handleStringLiteral());
            }
            else if (isIdentifierStart(source[pos])) {
                tokens.push_back(handleIdentifierOrKeyword());
            }
            else {
                tokens.emplace_back(Token::Type::Unknown, string(1, current), line, column);
                pos++;
                column++;
            }
        }
        else if (isIdentifierStart(current)) {
            tokens.push_back(handleIdentifierOrKeyword());
        }
        else if (isdigit(current)) {
            tokens.push_back(handleNumber());
        }
        else if (current == '\'') {
            tokens.push_back(handleCharacterConstant());
        }
        else if (current == '"') {
            tokens.push_back(handleStringLiteral());
        }
        else if (std::any_of(operators.begin(), operators.end(), [current](const auto& op) { return op.first[0] == current; })) {
            tokens.push_back(handleOperator());
        }
        else if (std::find(punctuators.begin(), punctuators.end(), current) != punctuators.end()) {
            tokens.push_back(handlePunctuator());
        }
        else {
            tokens.emplace_back(Token::Type::Unknown, string(1, current), line, column);
            pos++;
            column++;
        }
    }
    return tokens;
}

void Lexer::advance() {
    if (pos < source.size()) {
        if (source[pos] == '\n') {
            line++;
            column = 1;
        }
        else {
            column++;
        }
        pos++;
    }
}

char Lexer::peek() const {
    if (pos + 1 < source.size()) {
        return source[pos + 1];
    }
    return '\0'; // 返回空字符表示没有下一个字符
}

void Lexer::skipWhitespace() {
    while (pos < source.size() && isspace(source[pos])) {
        advance();
    }
}
void Lexer::skipComment() {
    while (pos < source.size() && source[pos] != '\n') {
        advance();
    }
    if (pos < source.size()) {
        advance(); // 跳过换行符
    }
}

void Lexer::skipMultiLineComment() {
    advance(); // 跳过 /* 的第一个 *
    while (pos < source.size()) {
        if (source[pos] == '*' && pos + 1 < source.size() && source[pos + 1] == '/') {
            pos += 2; // 跳过 */
            break;
        }
        advance();
    }
}

Token Lexer::handleIdentifierOrKeyword() {
    size_t start = pos;
    while (pos < source.size() && isIdentifierPart(source[pos])) {
        advance();
    }
    string identifier = source.substr(start, pos - start);

    auto it = std::find(keywords.begin(), keywords.end(), identifier);
    if (it != keywords.end()) {
        // 关键字处理
        size_t index = std::distance(keywords.begin(), it);
        return Token(Token::Type::Keyword, to_string(index), line, column);
    }
    else {
        // 标识符处理
        auto id_it = std::find_if(identifierDictionary.begin(), identifierDictionary.end(), [&identifier](const auto& entry) { return entry.first == identifier; });
        if (id_it == identifierDictionary.end()) {
            identifierDictionary.emplace_back(identifier, identifierDictionary.size());
        }
        size_t index = std::find_if(identifierDictionary.begin(), identifierDictionary.end(), [&identifier](const auto& entry) { return entry.first == identifier; })->second;
        return Token(Token::Type::Identifier, to_string(index), line, column);
    }
}

Token Lexer::handleNumber() {
    size_t start = pos;
    if (source[pos] == '0' && (pos + 1 < source.size() && (source[pos + 1] == 'x' || source[pos + 1] == 'X'))) {
        // 十六进制数
        pos += 2;
        while (pos < source.size() && isHexDigit(source[pos])) {
            advance();
        }
    }
    else if (source[pos] == '0') {
        // 八进制数
        pos++;
        while (pos < source.size() && isOctalDigit(source[pos])) {
            advance();
        }
    }
    else {
        // 十进制数
        while (pos < source.size() && isdigit(source[pos])) {
            advance();
        }
    }
    if (pos < source.size() && source[pos] == '.') {
        advance(); // 跳过小数点
        while (pos < source.size() && isdigit(source[pos])) {
            advance();
        }
    }

    // 科学记数法
    if (pos < source.size() && (source[pos] == 'e' || source[pos] == 'E')) {
        advance(); // 跳过 'e' 或 'E'

        // 可选的符号
        if (pos < source.size() && (source[pos] == '+' || source[pos] == '-')) {
            advance(); // 跳过符号
        }

        // 指数部分
        while (pos < source.size() && isdigit(source[pos])) {
            advance();
        }
    }

    string number = source.substr(start, pos - start);
    Token::Type type = number.find('.') != string::npos ? Token::Type::FloatingConstant : Token::Type::IntegerConstant;

    // 检查是否重复
    auto it = std::find(constantTable.begin(), constantTable.end(), number);
    if (it == constantTable.end()) {
        constantTable.push_back(number);
    }
    size_t tablePos = std::distance(constantTable.begin(), std::find(constantTable.begin(), constantTable.end(), number));

    return Token(type, to_string(tablePos), line, column);
}

Token Lexer::handleCharacterConstant() {
    size_t start = pos;
    advance(); // 跳过开始的单引号
    while (pos < source.size() && source[pos] != '\'') {
        if (source[pos] == '\\') { // 处理转义字符
            advance();
        }
        advance();
    }
    if (pos < source.size()) {
        advance(); // 跳过结束的单引号
    }
    string character = source.substr(start + 1, pos - start - 2);

    // 检查是否重复
    auto it = std::find(characterConstantTable.begin(), characterConstantTable.end(), character);
    if (it == characterConstantTable.end()) {
        characterConstantTable.push_back(character);
    }
    size_t tablePos = std::distance(characterConstantTable.begin(), std::find(characterConstantTable.begin(), characterConstantTable.end(), character));

    return Token(Token::Type::CharacterConstant, to_string(tablePos), line, column);
}

Token Lexer::handleStringLiteral() {
    size_t start = pos;
    advance(); // 跳过开始的双引号
    while (pos < source.size() && source[pos] != '"') {
        if (source[pos] == '\\') { // 处理转义字符
            advance();
        }
        advance();
    }
    if (pos < source.size()) {
        advance(); // 跳过结束的双引号
    }
    string strLiteral = source.substr(start + 1, pos - start - 2);

    // 检查是否重复
    auto it = std::find(stringLiteralTable.begin(), stringLiteralTable.end(), strLiteral);
    if (it == stringLiteralTable.end()) {
        stringLiteralTable.push_back(strLiteral);
    }
    size_t tablePos = std::distance(stringLiteralTable.begin(), std::find(stringLiteralTable.begin(), stringLiteralTable.end(), strLiteral));

    return Token(Token::Type::StringLiteral, to_string(tablePos), line, column);
}
Token Lexer::handleHeaderName() {
    size_t start = pos;
    advance(); // 跳过起始的 <
    while (pos < source.size() && source[pos] != '>') {
        if (source[pos] == '\\') { // 处理转义字符
            advance();
        }
        advance();
    }
    if (pos < source.size()) {
        advance(); // 跳过结束的 >
    }
    string headerName = source.substr(start + 1, pos - start - 2);
    size_t tablePos = addToTable(headerName, Token::Type::HeaderName);
    return Token(Token::Type::HeaderName, to_string(tablePos), line, column);
}

Token Lexer::handlePPNumber() {
    size_t start = pos;
    while (pos < source.size() && (isdigit(source[pos]) || source[pos] == '.')) {
        advance();
    }
    string ppNumber = source.substr(start, pos - start);
    size_t tablePos = addToTable(ppNumber, Token::Type::PPNumber);
    return Token(Token::Type::PPNumber, to_string(tablePos), line, column);
}

Token Lexer::handleOperator() {
    size_t start = pos;
    string op(1, source[pos]);
    advance();
    if (pos < source.size()) {
        string potential_op = op + source[pos];
        auto it = std::find_if(operators.begin(), operators.end(), [&potential_op](const auto& entry) { return entry.first == potential_op; });
        if (it != operators.end()) {
            op = potential_op;
            advance();
        }
    }
    auto it = std::find_if(operators.begin(), operators.end(), [&op](const auto& entry) { return entry.first == op; });
    size_t index = std::distance(operators.begin(), it);
    return Token(Token::Type::Operator, to_string(index), line, column);
}

Token Lexer::handlePunctuator() {
    size_t start = pos;
    string punctuator(1, source[pos]);
    advance();
    auto it = std::find(punctuators.begin(), punctuators.end(), punctuator[0]);
    size_t index = std::distance(punctuators.begin(), it);
    return Token(Token::Type::Punctuator, to_string(index), line, column);
}

bool isIdentifierStart(char c) {
    return isalpha(c) || c == '_';
}

bool isIdentifierPart(char c) {
    return isalnum(c) || c == '_';
}

bool isOctalDigit(char c) {
    return c >= '0' && c <= '7';
}

bool isHexDigit(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

string handleEscapeSequence(const string& source, size_t& pos) {
    string escapeSeq;
    if (pos < source.size() && source[pos] == '\\') {
        escapeSeq += source[pos++];
        if (pos < source.size()) {
            char nextChar = source[pos++];
            switch (nextChar) {
            case 'n': escapeSeq += '\n'; break;
            case 't': escapeSeq += '\t'; break;
            case 'r': escapeSeq += '\r'; break;
            case '\\': escapeSeq += '\\'; break;
            case '\'': escapeSeq += '\''; break;
            case '"': escapeSeq += '"'; break;
            default: escapeSeq += nextChar; break; // 其他字符直接添加
            }
        }
    }
    return escapeSeq;
}

string get_source_from_txt(const string& file_path, string* error_msg) {
    std::ifstream file(file_path, std::ios::binary);
    if (!file.is_open()) {
        if (error_msg) *error_msg = "无法打开文件: " + file_path;
        return "";
    }

    // 去除UTF-8 BOM头
    char bom[3] = { 0 };
    file.read(bom, 3);
    if (!(bom[0] == '\xEF' && bom[1] == '\xBB' && bom[2] == '\xBF')) {
        file.seekg(0); // 没有BOM说明文件从开头开始
    }

    // 使用stringstream读取整个文件内容
    std::stringstream content_stream;
    content_stream << file.rdbuf();

    if (file.bad()) {
        if (error_msg) *error_msg = "读取文件时发生错误";
        return "";
    }

    return content_stream.str();
}

// 修改 print_tokens 输出格式
void print_tokens(const std::vector<Token>& tokens, const Lexer& lexer) {
    std::ofstream outFile("tokens.txt");
    if (outFile.is_open()) {
        // 输出 tokens 序列
        for (const auto& token : tokens) {
            std::string tableName;
            std::string tablePos = token.getValue();
            switch (token.getType()) {
            case Token::Type::Identifier:
                tableName = "IdentifierDictionary";
                break;
            case Token::Type::IntegerConstant:
            case Token::Type::FloatingConstant:
            case Token::Type::PPNumber:
                tableName = "ConstantTable";
                break;
            case Token::Type::CharacterConstant:
                tableName = "CharacterConstantTable";
                break;
            case Token::Type::StringLiteral:
                tableName = "StringLiteralTable";
                break;
            case Token::Type::Keyword:
                tableName = "KeywordDictionary";
                break;
            case Token::Type::Operator:
                tableName = "OperatorDictionary";
                break;
            case Token::Type::Punctuator:
                tableName = "PunctuatorDictionary";
                break;
            default:
                tableName = tokenTypeToString(token.getType());
                break;
            }
            outFile << "<" << tableName << ", " << tablePos << ", " << token.getLine() << ", " << token.getColumn() << ">" << endl;
        }
        outFile << std::endl;

        // 输出 CharacterConstantTable
        outFile << "CharacterConstantTable:";
        for (size_t i = 0; i < lexer.getCharacterConstantTable().size(); ++i) {
            if (i != 0) {
                outFile << " ";
            }
            outFile << lexer.getCharacterConstantTable()[i];
        }
        outFile << std::endl;

        // 输出 StringLiteralTable
        outFile << "StringLiteralTable:";
        for (size_t i = 0; i < lexer.getStringLiteralTable().size(); ++i) {
            if (i != 0) {
                outFile << " ";
            }
            outFile << lexer.getStringLiteralTable()[i];
        }
        outFile << std::endl;

        // 输出 ConstantTable
        outFile << "ConstantTable:";
        for (size_t i = 0; i < lexer.getConstantTable().size(); ++i) {
            if (i != 0) {
                outFile << " ";
            }
            outFile << lexer.getConstantTable()[i];
        }
        outFile << std::endl;

        // 输出 IdentifierDictionary
        outFile << "IdentifierDictionary:";
        for (size_t i = 0; i < lexer.getIdentifierDictionary().size(); ++i) {
            if (i != 0) {
                outFile << " ";
            }
            outFile << lexer.getIdentifierDictionary()[i].first;
        }
        outFile << std::endl;

        outFile.close();
    }
    else {
        std::cerr << "无法打开文件 tokens.txt" << std::endl;
    }
}

size_t Lexer::addToTable(const string& value, Token::Type type) {
    switch (type) {
    case Token::Type::IntegerConstant:
    case Token::Type::FloatingConstant:
    case Token::Type::PPNumber:
        constantTable.push_back(value);
        return constantTable.size() - 1;
    case Token::Type::CharacterConstant:
        characterConstantTable.push_back(value);
        return characterConstantTable.size() - 1;
    case Token::Type::StringLiteral:
        stringLiteralTable.push_back(value);
        return stringLiteralTable.size() - 1;
    case Token::Type::HeaderName:
        constantTable.push_back(value);
        return constantTable.size() - 1;
    default:
        return 0;
    }
}

std::string tokenTypeToString(Token::Type type) {
    switch (type) {
    case Token::Type::Keyword: return "Keyword";
    case Token::Type::Identifier: return "Identifier";
    case Token::Type::IntegerConstant: return "IntegerConstant";
    case Token::Type::FloatingConstant: return "FloatingConstant";
    case Token::Type::CharacterConstant: return "CharacterConstant";
    case Token::Type::StringLiteral: return "StringLiteral";
    case Token::Type::Operator: return "Operator";
    case Token::Type::Punctuator: return "Punctuator";
    case Token::Type::HeaderName: return "HeaderName";
    case Token::Type::PPNumber: return "PPNumber";
    case Token::Type::Comment: return "Comment";
    case Token::Type::Whitespace: return "Whitespace";
    case Token::Type::Unknown: return "Unknown";
    default: return "Unknown";
    }
}