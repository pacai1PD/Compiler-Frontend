#pragma once 
#ifndef EXPRESSION_ANALYZER_H
#define EXPRESSION_ANALYZER_H

#include<iostream>
#include<vector>
#include<cstdio>
#include<cstring>
#include<string>
#include<unordered_set>
#include<sstream>
#include<fstream>


using namespace std;

// ���ű��ܱ�
struct SymbolTableCell
{
    string name;
    string type;
    char cat;    // ���f(����), v(����), vn(�����β�), vf(��ֵ�β�)
    int addr; // ��ַ����������������
};

// ��Ԫʽ�ṹ��
struct Quadruple
{
    string op;
    string arg1;
    string arg2;
    string result;

    Quadruple(string o, string a1, string a2, string r)
        : op(o), arg1(a1), arg2(a2), result(r)
    {
    }
};

class ExpressionAnalyzer
{
//public:
    int line=1;
    // �ݹ��½�
    string expression;
    int index;
    // #define current trytrytry()
// 由于宏定义在类外部可能无法访问类的成员变量，将其改为类内的成员函数
// 这样可以正常访问类的成员变量 expression 和 index
char getCurrent() {
    return expression[index];
}
    vector<Quadruple> quads;            // ��Ԫʽ�б�
    int tempCount;                      // ��ʱ����������
    int labelCount;                     // ��ǩ������
    string currentFunc;                 // ��ǰ������
    bool hasReturn;                     // �����Ƿ���return���
    unordered_set<string> declaredVars; // �򵥷��ű�
    //vector<SymbolTableCell> symbolVector;    // ���ű�
    string currentType;                 // ��ǰ����������
    int addr;

    // �����µ���ʱ����
    string newTemp();
    //{
    //    string tempName = "t" + to_string(tempCount++);
    //    symbolVector.push_back({ tempName, "int", 'v', addr }); // ��������Ϊ int
    //    addr += typeSize("int");
    //    declaredVars.insert(tempName);
    //    return tempName;
    //}

    // �����µı�ǩ
    string newLabel()
    {
        return "L" + to_string(labelCount++);
    }

    // ������Ԫʽ
    void emit(string op, string arg1, string arg2, string result)
    {
        quads.push_back(Quadruple(op, arg1, arg2, result));
    }

    // ��ӡ��Ԫʽ
    void printQuads()
    {
        FILE* file;
        if (freopen_s(&file, "quads.txt", "w", stdout) != 0)
        {
            cerr << "Error opening file quads.txt" << endl;
            return;
        }

        for (auto& quad : quads)
        {
            cout << "(" << quad.op << ", " << quad.arg1 << ", " << quad.arg2 << ", " << quad.result << ")\n";
        }

        fclose(file);
        // ���������Ĭ��
        freopen_s(&file, "CON", "w", stdout); // �ָ����������̨
    }

    char trytrytry()
    {
        cout << expression[index];
        return expression[index];
    }

    void fun();                  // ����
    void type();                 // ����
    string var(bool isPron = 0); // ���� (���ر�����)
    string expr();               // ����ʽ (������ʱ����)
    string expr_prime(string temp);
    string term(); // �� (������ʱ����)
    string term_prime(string temp);
    string factor();     // ���� (������ʱ����)
    void pron();         // ����
    void assignOrCall(); // ��ֵ��������
    void declaration();  // �������
    string rightValue(); // ��ֵ (������ʱ����)
    void argumentList(); // �����б�
    void argument();     // ����
    string logicExpr();  // �߼�����ʽ (������ʱ����)
    string logicOp();    // �߼������ (���������)
    bool isLogicOp();
    void whileStmt();  // while���
    void ifStmt();     // if���
    void returnStmt(); // return���
    void sentence();   // ����
    int testToken();   // ����token����

    void skip();

    bool match(char c);

    void matchType(char c);

public:
    vector<SymbolTableCell> symbolVector;    // ���ű�

    // ���캯�����������ʽ
    ExpressionAnalyzer(const string& expr)
        : expression(expr), index(0), tempCount(0),
        labelCount(0), hasReturn(false), currentType("") {
    }

    // ���������
    bool analyze();

    // ��ӡ���ű�
    void printSymbolTable();
};

#endif