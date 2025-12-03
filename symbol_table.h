#pragma once 
#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <iostream>
#include <cstring>
#include <stdexcept>

#define TEMP_SPACE 256  // 为临时变量预留256字节空间
#define HASH_SIZE 211

typedef struct SymbolEntry SymbolEntry;
typedef struct FieldList FieldList;
typedef struct Type Type;
struct Scope;
struct SymbolTable;
struct ActivationRecord;

int calculate_frame_size(SymbolTable* table);
ActivationRecord* find_static_link(SymbolTable* table);
void free_scope_symbols(Scope* scope);

// 存储类别
typedef enum {
    SC_AUTO,       // 默认
    SC_STATIC,
    SC_EXTERN,
    SC_REGISTER,
    SC_TYPEDEF     // typedef定义的类型名
} StorageClass;

// 类型种类
typedef enum {
    TK_PRIMITIVE,  // 基础类型
    TK_ARRAY,
    TK_FUNCTION,
    TK_POINTER,
    TK_STRUCT,
    TK_UNION,
    TK_ENUM
} TypeKind;

// 基础类型表
typedef enum {
    DT_INT,
    DT_FLOAT,
    DT_CHAR,
    DT_BOOL,
    DT_VOID,
    DT_STRING
} DataType;

// 符号类型
typedef enum {
    ST_VARIABLE,     // 变量
    ST_FUNCTION,     // 函数
    ST_PARAMETER,    // 函数参数
    ST_TEMPORARY,    // 临时变量
    ST_CONSTANT,     // 常量
    ST_TYPE_NAME,    // 类型名(typedef)
    ST_FIELD         // 结构体
} SymbolType;

// 标识符类型
typedef struct Type {
    TypeKind kind;           // 类型种类
    int size;                // 类型大小（字节）

    union {
        // 基础类型
        struct {
            DataType base_type;
        } primitive;

        // 数组类型
        struct {
            struct Type* elem_type;  // 元素类型
            int* dimensions;         // 各维度大小
            int dim_count;           // 维度数量
        } array;

        // 指针类型
        struct {
            struct Type* pointed_type; // 指向的类型
        } pointer;

        // 函数类型
        struct {
            struct Type* return_type;  // 返回类型
            Type** params;      // 参数列表
            int param_count;           // 参数数量
            bool has_varargs;          // 是否可变参数
        } function;

        // 结构体/联合
        struct {
            char tag[50];             // 标签名
            FieldList* fields;
            bool is_complete;          // 是否完整定义
        } aggregate;
    } u;
} Type;

// 结构体字段
typedef struct FieldList {
    char name[50];
    Type* type;
    int offset;              // 在结构体中的偏移
    int bit_width;           // 位域宽度
    struct FieldList* next;  // 下一个字段
} FieldList;

// 符号表项
typedef struct SymbolEntry {
    // 基本信息
    char* name;              // 符号名
    SymbolType kind;         // 标识符类型
    Type* type;              // 数据类型
    Scope* scope;            // 所属作用域

    // 存储类别
    StorageClass storage_class;

    // 位置信息
    union {
        int offset;         // 局部变量偏移量
        void* address;      // 全局变量/函数地址
    } location;

    // 特定类型信息
    union {
        // 函数信息
        struct {
            bool defined;       // 是否已定义
            bool has_body;      // 是否有函数体
        } func;

        // 变量信息
        struct {
            bool is_const;      // 是否为常量
            bool is_volatile;   // 是否为volatile
        } var;

        // 常量值
        union {
            int int_val;
            float float_val;
            char* str_val;
        } const_value;
    } attr;

    // 源代码位置
    const char* filename;    // 源文件名
    int line;                // 行号

    // 链接指针
    SymbolEntry* next;       // 同一作用域的下一个符号
    SymbolEntry* prev;       // 同一作用域的上一个符号
} SymbolEntry;

// 作用域栈结构
typedef struct Scope {
    int level;               // 作用域层级
    int id;                  // 作用域唯一ID
    SymbolEntry* symbols;    // 本作用域的符号
    struct Scope* prev;      // 上一个作用域
    struct Scope* next;      // 下一个作用域
    SymbolEntry* hash_table[HASH_SIZE]; // 每个作用域独立的哈希表
} Scope;

// 符号表管理
typedef struct SymbolTable {
    Scope* current_scope;    // 当前作用域
    int next_scope_id;       // 下一个作用域ID
    int temp_var_count;      // 临时变量计数器
} SymbolTable;

// 活动记录
typedef struct ActivationRecord {
    // 基本信息
    char* func_name;
    int frame_size;          // 栈帧大小
    void* frame_base;        // 栈帧基址
    struct ActivationRecord* static_link; // 静态链接
    struct ActivationRecord* dynamic_link; // 动态链接
    SymbolTable* local_table; // 局部符号表
} ActivationRecord;

// 哈希实现
unsigned int hash(const char* name);

// 进入新作用域
void enter_scope(SymbolTable* table);

// 退出当前作用域
void exit_scope(SymbolTable* table);

// 插入符号到当前作用域
SymbolEntry* insert_symbol(SymbolTable* table, const char* name, SymbolType kind, Type* type);

// 从当前作用域删除符号
bool remove_symbol(SymbolTable* table, const char* name);

// 在当前作用域查找符号
SymbolEntry* lookup_current_scope(SymbolTable* table, const char* name);

// 在所有作用域查找符号
SymbolEntry* lookup_all_scopes(SymbolTable* table, const char* name);

// 递归释放类型结构
void free_type(Type* type);

// 创建临时变量
SymbolEntry* create_temp_var(SymbolTable* table, Type* type);

// 全局活动记录栈
extern ActivationRecord* ar_stack;

// 压入活动记录
void push_ar(ActivationRecord* ar);

// 弹出活动记录
ActivationRecord* pop_ar();

// 创建活动记录
ActivationRecord* create_ar(SymbolTable* table, const char* func_name);

// 释放活动记录
void free_ar(ActivationRecord* ar);

#endif // SYMBOL_TABLE_H