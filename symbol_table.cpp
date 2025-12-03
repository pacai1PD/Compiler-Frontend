#include "symbol_table.h"

// 全局活动记录栈
ActivationRecord* ar_stack = NULL;

// 哈希实现
unsigned int hash(const char* name) {
    unsigned hashval = 0;
    for (; *name; name++)
        hashval = *name + 2 ^ 5 - 1 * hashval;
    return hashval % HASH_SIZE;
}

// 进入新作用域
void enter_scope(SymbolTable* table) {
    Scope* new_scope = (Scope*)malloc(sizeof(Scope));
    new_scope->level = table->current_scope ? table->current_scope->level + 1 : 0;
    new_scope->id = table->next_scope_id++;
    new_scope->symbols = NULL;
    new_scope->prev = table->current_scope;
    new_scope->next = NULL;

    if (table->current_scope) {
        table->current_scope->next = new_scope;
    }
    table->current_scope = new_scope;
}

// 退出当前作用域
void exit_scope(SymbolTable* table) {
    if (!table->current_scope) return;

    Scope* prev_scope = table->current_scope->prev;
    free_scope_symbols(table->current_scope);
    free(table->current_scope);
    table->current_scope = prev_scope;
}

// 插入符号到当前作用域
SymbolEntry* insert_symbol(SymbolTable* table, const char* name, SymbolType kind, Type* type) {
    SymbolEntry* entry = (SymbolEntry*)malloc(sizeof(SymbolEntry));
    entry->name = _strdup(name);
    entry->kind = kind;
    entry->type = type;
    entry->scope = table->current_scope;
    entry->storage_class = StorageClass::SC_AUTO;

    // 添加到当前作用域的符号链表
    entry->next = table->current_scope->symbols;
    entry->prev = NULL;
    if (table->current_scope->symbols) {
        table->current_scope->symbols->prev = entry;
    }
    table->current_scope->symbols = entry;

    // 同时添加到哈希表
    unsigned int h = hash(name);
    entry->next = table->current_scope->hash_table[h];
    table->current_scope->hash_table[h] = entry;

    return entry;
}

// 从当前作用域删除符号
bool remove_symbol(SymbolTable* table, const char* name) {
    Scope* scope = table->current_scope;
    SymbolEntry* entry = scope->symbols;

    while (entry) {
        if (strcmp(entry->name, name) == 0) {
            // 从作用域链表中删除
            if (entry->prev) {
                entry->prev->next = entry->next;
            }
            else {
                scope->symbols = entry->next;
            }

            if (entry->next) {
                entry->next->prev = entry->prev;
            }

            // 从哈希表中删除
            unsigned int h = hash(name);
            SymbolEntry* hash_entry = table->current_scope->hash_table[h];
            SymbolEntry* prev_hash_entry = NULL;

            while (hash_entry) {
                if (hash_entry == entry) {
                    if (prev_hash_entry) {
                        prev_hash_entry->next = hash_entry->next;
                    }
                    else {
                        table->current_scope->hash_table[h] = hash_entry->next;
                    }
                    break;
                }
                prev_hash_entry = hash_entry;
                hash_entry = hash_entry->next;
            }

            free(entry->name);
            free(entry);
            return true;
        }
        entry = entry->next;
    }
    return false;
}

// 在当前作用域查找符号
SymbolEntry* lookup_current_scope(SymbolTable* table, const char* name) {
    Scope* scope = table->current_scope;
    SymbolEntry* entry = scope->symbols;

    while (entry) {
        if (strcmp(entry->name, name) == 0) {
            return entry;
        }
        entry = entry->next;
    }
    return NULL;
}

// 在所有作用域查找符号
SymbolEntry* lookup_all_scopes(SymbolTable* table, const char* name) {
    unsigned int h = hash(name);
    SymbolEntry* entry = table->current_scope->hash_table[h];

    while (entry) {
        if (strcmp(entry->name, name) == 0) {
            return entry;
        }
        entry = entry->next;
    }
    return NULL;
}

// 递归释放类型结构
void free_type(Type* type) {
    if (!type) return;

    switch (type->kind) {
    case TypeKind::TK_PRIMITIVE:
        // 基础类型无需额外释放
        break;

    case TypeKind::TK_ARRAY:
        // 释放数组维度信息
        if (type->u.array.dimensions) {
            free(type->u.array.dimensions);
        }
        // 递归释放元素类型
        free_type(type->u.array.elem_type);
        break;

    case TypeKind::TK_POINTER:
        // 递归释放指向的类型
        free_type(type->u.pointer.pointed_type);
        break;

    case TypeKind::TK_FUNCTION:
        // 释放参数列表
        if (type->u.function.params) {
            for (int i = 0; i < type->u.function.param_count; i++) {
                free(type->u.function.params[i]);
            }
            free(type->u.function.params);
        }
        // 递归释放返回类型
        free_type(type->u.function.return_type);
        break;

    case TypeKind::TK_STRUCT:
    case TypeKind::TK_UNION:
        // 释放字段链表
        if (type->u.aggregate.fields) {
            FieldList* field = type->u.aggregate.fields;
            while (field) {
                FieldList* next = field->next;
                // 递归释放字段类型
                free_type(field->type);
                free(field);
                field = next;
            }
        }
        break;

    case TypeKind::TK_ENUM:
        // 枚举类型无需额外处理
        break;
    }

    // 最后释放类型结构本身
    free(type);
}

// 释放作用域中的所有符号
void free_scope_symbols(Scope* scope) {
    SymbolEntry* entry = scope->symbols;
    while (entry) {
        SymbolEntry* next = entry->next;

        // 深度释放
        free(entry->name);
        free_type(entry->type); // 需要实现类型释放函数
        free(entry);
        entry = next;
    }
}

// 创建临时变量
SymbolEntry* create_temp_var(SymbolTable* table, Type* type) {
    char name[20];
    sprintf_s(name, "temp_%d", table->temp_var_count++);
    return insert_symbol(table, name, SymbolType::ST_TEMPORARY, type);
}

// 压入活动记录
void push_ar(ActivationRecord* ar) {
    if (!ar) return;

    ar->dynamic_link = ar_stack;
    ar_stack = ar;
}

// 弹出活动记录
ActivationRecord* pop_ar() {
    if (!ar_stack) return NULL;

    ActivationRecord* top = ar_stack;
    ar_stack = ar_stack->dynamic_link;
    return top;
}

// 创建活动记录
ActivationRecord* create_ar(SymbolTable* table, const char* func_name) {
    ActivationRecord* ar = (ActivationRecord*)malloc(sizeof(ActivationRecord));
    if (!ar) {
        fprintf(stderr, "Memory allocation failed for activation record\n");
        exit(EXIT_FAILURE);
    }

    ar->func_name = _strdup(func_name);
    ar->frame_size = calculate_frame_size(table);
    ar->static_link = find_static_link(table);
    ar->dynamic_link = NULL; // 动态链接在调用时设置
    ar->local_table = table;

    // 设置栈帧基址（实际运行时由调用约定决定）
    ar->frame_base = NULL;

    return ar;
}

// 释放活动记录
void free_ar(ActivationRecord* ar) {
    if (!ar) return;

    free(ar->func_name);
    free(ar);
}

// 查找静态链接的活动记录
ActivationRecord* find_static_link(SymbolTable* table) {
    if (!table || !table->current_scope || table->current_scope->level <= 1) {
        return NULL; // 全局作用域或第一层嵌套作用域没有静态链接
    }

    // 查找上一级作用域
    Scope* parent_scope = table->current_scope->prev;
    while (parent_scope) {
        if (parent_scope->level == table->current_scope->level - 1) {
            break;
        }
        parent_scope = parent_scope->prev;
    }

    if (!parent_scope) {
        return NULL; // 找不到父作用域
    }

    // 在活动记录栈中查找对应的活动记录
    ActivationRecord* current_ar = ar_stack;
    while (current_ar) {
        // 检查活动记录的作用域ID是否匹配
        if (current_ar->local_table &&
            current_ar->local_table->current_scope &&
            current_ar->local_table->current_scope->id == parent_scope->id) {
            return current_ar;
        }
        current_ar = current_ar->dynamic_link;
    }

    return NULL; // 找不到对应的活动记录
}

// 计算函数栈帧大小
int calculate_frame_size(SymbolTable* table) {
    int size = 0;
    SymbolEntry* entry = table->current_scope->symbols;

    while (entry) {
        if (entry->kind == SymbolType::ST_VARIABLE ||
            entry->kind == SymbolType::ST_PARAMETER) {
            size += entry->type->size;
        }
        entry = entry->next;
    }

    // 加上临时变量空间
    size += TEMP_SPACE;

    return size;
}