#include "Lexer.h"
#include "ExpressionAnalyzer.h"
#include "TerminalCode.h"
#include "optimizer.h"

int main() {
    // 词法分析
    Lexer lexer(get_source_from_txt("test.txt"));
    vector<Token> tokens = lexer.tokenize();

    print_tokens(tokens, lexer);

    // 语法分析 四元式 符号表
    ifstream fin("test.txt");
    if (!fin)
    {
        cout << "Cannot open file!" << endl;
        return 1;
    }
    stringstream buffer;
    buffer << fin.rdbuf();
    string content = buffer.str();

    ExpressionAnalyzer analyzer(content);
    analyzer.analyze();

    // 优化
    vector<Quadruple> quads = read_quadruples("quads.txt");// 读取四元式
    optimize(quads, quads.size());
    write_optimized_quads(quads, "optimized_quads.txt");// 输出优化结果
    cout << "优化完成，结果已保存到 optimized_quads.txt" << endl;


    // 目标代码
    CodeGenerator codeGenerator(analyzer);
    codeGenerator.readQuadsFromFile("optimized_quads.txt");
    codeGenerator.generateAssemblyCode("assembly_code.txt");


    // system("pause");

    return 0;
}