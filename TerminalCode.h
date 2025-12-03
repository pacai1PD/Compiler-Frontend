// TerminalCode.h
#pragma once 
#ifndef TERMINALCODE_H
#define TERMINALCODE_H

#include <vector>
#include <string>
#include <fstream>
#include <unordered_map>
#include "ExpressionAnalyzer.h"

// ���� Quadruple �ṹ�嶨���� ExpressionAnalyzer.h ��

// ������������
class CodeGenerator {
public:
    // �޸Ĺ��캯�������� ExpressionAnalyzer ���������
    CodeGenerator(const ExpressionAnalyzer& analyzer);
    void readQuadsFromFile(const std::string& filename);       // ���ļ���ȡ��Ԫʽ
    void generateAssemblyCode(const std::string& outputFile);  // ���ɻ�����

private:
    enum QuadType { FUNCTION, LABEL, PARAM, ARG, ADD, SUB, MUL, DIV, ASSIGN, RET, JMP, JZ, JNZ, CALL, ARRAY_ADDR, INIT_ARRAY, INIT_LIST, ADD_TO_LIST, LT, GT, EQ, AND, OR, LE, GE, NOT, NEQ, UNKNOWN };
    QuadType getQuadType(const std::string& op) const;
    void emitDataSegment(std::ofstream& outFile) const;
    void emitStackSegment(std::ofstream& outFile) const;
    void emitCodeSegmentStart(std::ofstream& outFile) const;
    void emitFunctionStart(const std::string& funcName, std::ofstream& outFile) const;
    void emitLabel(const std::string& label, std::ofstream& outFile) const;
    void emitParamDeclaration(const std::string& paramName, std::ofstream& outFile) const;
    void emitArgumentPassing(const std::string& src, const std::string& dest, std::ofstream& outFile) const;
    void emitArithmeticOperation(const std::string& op, const std::string& arg1, const std::string& arg2, const std::string& result, std::ofstream& outFile) const;
    void emitAssignment(const std::string& src, const std::string& dest, std::ofstream& outFile) const;
    void emitReturnStatement(const std::string& value, std::ofstream& outFile) const;
    void emitFunctionEnd(std::ofstream& outFile) const;
    void emitCodeSegmentEnd(std::ofstream& outFile) const;
    void emitJump(const std::string& label, std::ofstream& outFile) const;
    void emitJumpIfTrue(const std::string& condition, const std::string& label, std::ofstream& outFile) const;
    void emitJumpIfFalse(const std::string& condition, const std::string& label, std::ofstream& outFile) const;
    void emitFunctionCall(const std::string& funcName, std::ofstream& outFile) const;
    void emitArrayAddress(const std::string& arrayName, const std::string& index, const std::string& result, std::ofstream& outFile) const;
    void emitArrayInitialization(const std::string& arrayName, const std::string& size, std::ofstream& outFile) const;
    void emitListInitialization(const std::string& listName, std::ofstream& outFile) const;
    void emitAddToList(const std::string& value, const std::string& listName, std::ofstream& outFile) const;
    void emitLogicalOperation(const std::string& op, const std::string& arg1, const std::string& arg2, const std::string& result, std::ofstream& outFile) const;

    std::vector<Quadruple> quads;       // �洢��Ԫʽ
    const ExpressionAnalyzer& analyzer; // ���� ExpressionAnalyzer ����
};

#endif // TERMINALCODE_H