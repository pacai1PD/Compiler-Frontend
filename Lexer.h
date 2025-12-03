#pragma once

#ifndef LEXER_H
#define LEXER_H

#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <fstream>
#include <sstream>
#include <algorithm> // Ensure this is included for std::any_of

using namespace std;

// --------------------- Token �� ---------------------
class Token {
public:
    enum class Type {
        Keyword,          // �ؼ���
        Identifier,       // ��ʶ��
        IntegerConstant,  // ��������
        FloatingConstant, // ���㳣��
        CharacterConstant,// �ַ�����
        StringLiteral,    // �ַ���������
        Operator,         // �����
        Punctuator,       // ������
        HeaderName,       // ͷ�ļ���
        PPNumber,         // Ԥ��������
        Comment,          // ע��
        Whitespace,       // �հ׷�
        Unknown           // δ֪����
    };

    Token(Type type, const string& value, size_t line, size_t column)
        // 由于提示 "column" 不是类 "Token" 的非静态数据成员或基类，若此错误存在，需检查类定义。
        // 但从当前代码看，column 是 Token 类的私有成员，正常情况下可初始化。
        // 若错误确实存在，可能需要修正类定义，这里假设类定义无误，正常初始化。
        : type(type), value(value), line(line), column(column) {
    }

    Type getType() const;
    string getValue() const;
    size_t getLine() const;
    size_t getColumn() const;

private:
    Type type;
    string value;
    size_t line;
    size_t column;
};

// --------------------- Lexer �� ---------------------
// --------------------- Lexer 类 ---------------------
class Lexer {
public:
    explicit Lexer(const string& source);

    vector<Token> tokenize();

    // 获取相应的表
    const vector<string>& getConstantTable() const { return constantTable; }
    const vector<string>& getCharacterConstantTable() const { return characterConstantTable; }
    const vector<string>& getStringLiteralTable() const { return stringLiteralTable; }
    const vector<pair<string, size_t>>& getIdentifierDictionary() const { return identifierDictionary; }

private:
    string source;                // 源文本
    size_t pos = 0;               // 当前字符位置
    size_t line = 1;              // 当前行号
    size_t column = 1;            // 当前列号

    // C语言关键字列表
    const vector<string> keywords = {
        "auto", "double", "int", "struct", "break", "else", "long", "switch",
        "case", "enum", "register", "typedef", "char", "extern", "return", "union",
        "const", "float", "short", "unsigned", "for", "signed", "void", "default",
        "goto", "sizeof", "volatile", "do", "if", "static", "while", "continue"
    };

    // C语言操作符列表
    const vector<pair<string, Token::Type>> operators = {
        {"+", Token::Type::Operator},    {"++", Token::Type::Operator},   {"+=", Token::Type::Operator},
        {"-", Token::Type::Operator},    {"--", Token::Type::Operator},   {"-=", Token::Type::Operator},
        {"*", Token::Type::Operator},    {"*=", Token::Type::Operator},
        {"/", Token::Type::Operator},    {"/=", Token::Type::Operator},
        {"%", Token::Type::Operator},    {"%=", Token::Type::Operator},
        {"<<", Token::Type::Operator},   {"<<=", Token::Type::Operator},
        {">>", Token::Type::Operator},   {">>=", Token::Type::Operator},
        {"<", Token::Type::Operator},    {"<=", Token::Type::Operator},
        {">", Token::Type::Operator},    {">=", Token::Type::Operator},
        {"==", Token::Type::Operator},   {"!=", Token::Type::Operator},
        {"&", Token::Type::Operator},    {"&=", Token::Type::Operator},   {"&&", Token::Type::Operator},
        {"^", Token::Type::Operator},    {"^=", Token::Type::Operator},
        {"|", Token::Type::Operator},    {"|=", Token::Type::Operator},   {"||", Token::Type::Operator},
        {"=", Token::Type::Operator},    {".", Token::Type::Operator},    {"->", Token::Type::Operator},
        {"!", Token::Type::Operator},    {"sizeof", Token::Type::Operator},
        {",", Token::Type::Operator},     {"#", Token::Type::Operator},    {"##", Token::Type::Operator}
    };

    // C语言标点符号列表
    const vector<int> punctuators = {
        '[', ']', '(', ')', '{', '}', '*', ',', ':', ';', '#', '.', '.', '.', '.'
    };

    // 表
    vector<string> constantTable;
    vector<string> characterConstantTable;
    vector<string> stringLiteralTable;

    // 标识符字典
    vector<pair<string, size_t>> identifierDictionary;

    // --------------------- 词法分析辅助方法 ---------------------
    void advance();                              // 移动到下一个字符
    char peek() const;                           // 查看下一个字符而不移动位置
    void skipWhitespace();                       // 跳过空白符
    void skipComment();                          // 跳过注释
    void skipMultiLineComment();                 // 跳过多行注释

    // 处理标识符和关键字
    Token handleIdentifierOrKeyword();

    // 处理数字、字符常量和字符串字面量
    Token handleNumber();
    Token handleCharacterConstant();
    Token handleStringLiteral();

    // 预处理指令
    Token handleHeaderName();
    Token handlePPNumber();

    // 处理操作符和标点符号
    Token handleOperator();
    Token handlePunctuator();

    // 将值添加到相应的表中，返回位置
    size_t addToTable(const string& value, Token::Type type);
};

// --------------------- �������� ---------------------
bool isIdentifierStart(char c);                // �Ƿ�Ϊ��ʶ����ʼ�ַ�
bool isIdentifierPart(char c);                 // �Ƿ�Ϊ��ʶ������ַ�
bool isOctalDigit(char c);                     // �Ƿ�Ϊ�˽�������
bool isHexDigit(char c);                       // �Ƿ�Ϊʮ����������
string handleEscapeSequence(const string& source, size_t& pos); // ����ת������
string get_source_from_txt(const string& file_path, string* error_msg = nullptr);             // ���ı��ļ��ж�ȡԴ�ı�
void print_tokens(const vector<Token>& tokens, const Lexer& lexer); // ��ӡ����token
std::string tokenTypeToString(Token::Type type);

#endif