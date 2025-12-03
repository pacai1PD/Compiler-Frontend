#include"optimizer.h"

BasicBlock* divide_basic_blocks(const vector<Quadruple>& quads, int quad_count) {
    BasicBlock* head = NULL;
    BasicBlock* current = NULL;
    int block_start = 0;

    for (int i = 0; i < quad_count; i++) {

        if (quads[i].op == "JMP") {
            // 创建新基本块
            BasicBlock* block = (BasicBlock*)malloc(sizeof(BasicBlock));
            block->start_line = block_start;
            block->end_line = i;
            block->next = NULL;

            if (!head) head = block;
            if (current) current->next = block;//如果当前指针不为空，将当前块的next指针指向新块
            current = block;
            block_start = i + 1;
        }
    }
    return head;
}

// 判断参数是否为常量
int is_constant(const string& arg) {
    if (arg.empty()) return 0;

    size_t start = 0;
    if (arg[0] == '-') { // 处理负数
        if (arg.length() == 1) return 0; // 只有负号
        start = 1;
    }

    // 检查剩余字符是否都是数字
    for (size_t i = start; i < arg.length(); i++) {
        if (!isdigit(arg[i])) {
            return 0;
        }
    }
    return 1;
}

// 执行常量表达式计算
int evaluate(const string& op, int arg1, int arg2) {
    if (op == "+") return arg1 + arg2;
    if (op == "-") return arg1 - arg2;
    if (op == "*") return arg1 * arg2;
    if (op == "/") {
        if (arg2 == 0) {
            cerr << "错误：除零异常" << endl;
            return 0;
        }
        return arg1 / arg2;
    }
    cerr << "错误：未知操作符 " << op << endl;
    return 0;
}

// 常量表达式节省
void constant_folding(vector<Quadruple>& quads, int quad_count) {
    for (int i = 0; i < quad_count; i++) {
        if (is_constant(quads[i].arg1) && is_constant(quads[i].arg2)) {
            // 执行常量计算并替换
            int result = evaluate(quads[i].op,
                atoi(quads[i].arg1.c_str()),
                atoi(quads[i].arg2.c_str()));
            quads[i].arg1 = to_string(result);
            quads[i].op = "=";
            quads[i].arg2 = "";

            cout << "优化: 折叠常量表达式（" << i + 1 << " ）" << endl;
        }
    }
}

// 公共子表达式节省
void common_subexpression_elimination(vector<Quadruple>& quads, int quad_count) {

    for (int i = 0; i < quad_count; i++) {
        if (quads[i].op == "=") continue;

        for (int j = i + 1; j < quad_count; j++) {
            if (quads[i].op == quads[j].op &&
                quads[i].arg1 == quads[j].arg1 &&
                quads[i].arg2 == quads[j].arg2) {
                // 发现公共子表达式
                for (int k = j + 1; k < quad_count; k++) {
                    if (quads[k].arg1 == quads[j].result) {
                        quads[k].arg1 = quads[i].result;
                    }
                    else if (quads[k].arg2 == quads[j].result) {
                        quads[k].arg2 = quads[i].result;
                    }
                }

                quads[j].op = "";

                cout << "优化: 消除公共子表达式 （" << i + 1 << "） 和 （" << j + 1 << "）" << endl;
            }
        }
    }
}
// 删除无用赋值
void dead_code_elimination(vector<Quadruple>& quads, int quad_count) {

    vector<bool> used(quad_count, false);

    // 反向扫描标记被使用的变量
    for (int i = quad_count - 1; i > 0; i--) {
        if (quads[i].op == "=") {
            bool is_used = false;
            for (int j = i + 1; j < quad_count; j++) {
                if (quads[j].arg1 == quads[i].result ||
                    quads[j].arg2 == quads[i].result) {
                    is_used = true;
                    break;
                }
            }
            //如果变量未被使用，则将该赋值操作标记为删除
            if (!is_used) {
                quads[i].op = "";
                cout << "优化: 删除无用赋值 (" << i + 1 << ")" << endl;
            }
        }
    }
}

// 将循环不变代码外提
void move_out_of_loop(vector<Quadruple>& quads, int quad_index, int loop_start) {

    Quadruple invariant = quads[quad_index];

    // 在循环前创建空间并复制不变代码
    for (int i = quad_index; i > loop_start; i--) {
        quads[i] = quads[i - 1];
    }

}

// 判断表达式是否循环不变
bool is_invariant(const Quadruple& quad, const vector<Quadruple>& quads,
    int loop_start, int loop_end) {
    // 常量表达式是不变的
    if (is_constant(quad.arg1) && is_constant(quad.arg2)) {
        return true;
    }

    // 检查操作数是否在循环内被修改
    for (int i = loop_start; i <= loop_end; i++) {
        if (quad.arg1 == quads[i].result ||
            quad.arg2 == quads[i].result) {
            return false;
        }
    }

    return true;
}
// 循环优化
void loop_optimization(vector<Quadruple>& quads, int quad_count) {
    for (int i = 0; i < quad_count; i++) {
        // 在循环优化前添加标签映射表
        unordered_map<string, int> label_map;
        for (int i = 0; i < quad_count; i++) {
            if (quads[i].op == "LABEL") {
                label_map[quads[i].arg1] = i;
            }
        }

        // 修改跳转目标获取方式
        if (quads[i].op == "JMP" && i > 0) {
            // 从标签映射表获取目标行号
            int target = label_map[quads[i].arg1];
            if (target < i) {
                for (int j = target; j < i; j++) {
                    if (is_invariant(quads[j], quads, target, i)) {
                        move_out_of_loop(quads, j, target);
                        i--;
                        cout << "优化: 外提循环不变式 (" << j + 1 << ")" << endl;
                    }
                }
            }
        }
    }
}

// 读取四元式文件
vector<Quadruple> read_quadruples(const string& filename) {
    vector<Quadruple> quads;
    ifstream file(filename);

    if (!file.is_open()) {
        cerr << "无法打开文件: " << filename << endl;
        return quads;
    }

    string line;
    while (getline(file, line)) {
        // 跳过空行和注释
        if (line.empty() || line.find_first_not_of(' ') == string::npos) continue;

        // 移除括号
        size_t start = line.find('(');
        size_t end = line.find(')');
        if (start == string::npos || end == string::npos) continue;

        string content = line.substr(start + 1, end - start - 1);//剪切子串

        // 分割字段
        vector<string> tokens;
        string token;
        istringstream tokenStream(content);
        //- tokenStream 是创建的字符串流对象名称- content 是要处理的字符串内容，包含用逗号分隔的字段
        while (getline(tokenStream, token, ',')) {
            // 去除字段前后的空格
            token.erase(0, token.find_first_not_of(" \t"));//查找字符串中第一个不是空格位置
            token.erase(token.find_last_not_of(" \t") + 1);//删除尾端空格
            tokens.push_back(token);
        }

        if (tokens.size() == 4) {
            Quadruple quad(tokens[0], tokens[1], tokens[2], tokens[3]);
            quads.push_back(quad);
        }
    }

    file.close();
    return quads;
}

// 输出优化后的四元式
void write_optimized_quads(const vector<Quadruple>& quads, const string& filename) {
    ofstream file(filename);

    if (!file.is_open()) {
        cerr << "无法创建输出文件: " << filename << endl;
        return;
    }

    for (const auto& quad : quads) {
        // 跳过被标记为删除的四元式
        if (quad.op.empty()) continue;

        file << "(" << quad.op << ", " << quad.arg1 << ", "
            << quad.arg2 << ", " << quad.result << ")\n";
    }

    file.close();
}


void optimize(vector<Quadruple>& quads, int quad_count) {
    BasicBlock* blocks = divide_basic_blocks(quads, quad_count);
    constant_folding(quads, quad_count);
    common_subexpression_elimination(quads, quad_count);
    dead_code_elimination(quads, quad_count);
    loop_optimization(quads, quad_count);
}