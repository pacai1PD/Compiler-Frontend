#pragma once
#ifndef OPTIMIZIER_H
#define OPTIMIZIER_H
//优化部分：
//常值表达式节省，公共子表达式节省，删除无用赋值，循环优化，
//基本块划分

#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <unordered_map> 
#include "ExpressionAnalyzer.h" 

using namespace std;

// 基本块结构
typedef struct BasicBlock {
    int start_line;                 // 基本块起始行号
    int end_line;                   // 基本块结束行号
    struct BasicBlock* next;        // 指向下一个基本块的指针
} BasicBlock;

// 优化器主结构
typedef struct Optimizer {
    BasicBlock* basic_blocks;   // 指向基本块链表的指针
} Optimizer;

// // 四元组结构
// typedef struct Quadruple {
//     char* op;    // 操作符
//     char* arg1;  // 操作数1
//     char* arg2;  // 操作数2
//     char* result; // 结果
// } Quadruple;

// 四元式结构体
//struct Quadruple
//{
//    string op;
//    string arg1;
//    string arg2;
//    string result;
//
//    Quadruple(string o, string a1, string a2, string r)
//        : op(o), arg1(a1), arg2(a2), result(r) {
//    }
//};


// 基本块划分
BasicBlock* divide_basic_blocks(const vector<Quadruple>& quads, int quad_count) ;
   

// 判断参数是否为常量
int is_constant(const string& arg) ;
    

// 执行常量表达式计算
int evaluate(const string& op, int arg1, int arg2) ;

// 常量表达式节省
void constant_folding(vector<Quadruple>& quads, int quad_count) ;

// 公共子表达式节省
void common_subexpression_elimination(vector<Quadruple>& quads, int quad_count) ;
// 删除无用赋值
void dead_code_elimination(vector<Quadruple>& quads, int quad_count);
// 将循环不变代码外提
void move_out_of_loop(vector<Quadruple>& quads, int quad_index, int loop_start);
// 判断表达式是否循环不变
bool is_invariant(const Quadruple& quad, const vector<Quadruple>& quads,
    int loop_start, int loop_end) ;
// 循环优化
void loop_optimization(vector<Quadruple>& quads, int quad_count) ;
// 读取四元式文件
vector<Quadruple> read_quadruples(const string& filename);

// 输出优化后的四元式
void write_optimized_quads(const vector<Quadruple>& quads, const string& filename) ;

void optimize(vector<Quadruple>& quads, int quad_count);

#endif