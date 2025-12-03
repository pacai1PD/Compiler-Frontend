#include"ExpressionAnalyzer.h"

#define current expression[index]

int typeSize(string Type)
{
    if (Type == "int")
        return 4;
    else if (Type == "char")
        return 1;
    else if (Type == "float")
        return 4;
    else if (Type == "double")
        return 8;
    else
        return 0;
}

string ExpressionAnalyzer::newTemp()
{
    string tempName = "t" + to_string(tempCount++);
    symbolVector.push_back({ tempName, "int", 'v', addr }); // 假设类型为 int
    addr += typeSize("int");
    declaredVars.insert(tempName);
    return tempName;
}

void ExpressionAnalyzer::skip()
{
    while (index < expression.size() && (current == '\n' || isspace(current)))
    {
        line += (current == '\n'); // 统计行数
       index++;
    }
        
}

bool ExpressionAnalyzer::match(char c)
{
    if (current == c)
    {
        index++;
        return true;
    }
    return false;
}

void ExpressionAnalyzer::fun()
{
    type();
    string funcName = var(1);
    currentFunc = funcName;

    // 将函数名加入符号表
    symbolVector.push_back({ funcName, currentType, 'f', addr });
    addr += typeSize(currentType);
    declaredVars.insert(funcName); // 加入已声明集合

    // 生成函数入口四元式
    emit("FUNCTION", funcName, "_", "_");

    skip();
    if (match('('))
    {
        skip();
        if (!match(')'))
        {
            pron();
            skip();
            while (match(','))
            {
                skip();
                pron();
                skip();
            }
            skip();
            if (!match(')'))
            {
                cout << "on line:" << line << endl;
                cout << "Error: Function:excepted ')'" << endl;
                exit(1);
            }
        }
    }
    else
    {
        cout << "on line:" << line << endl;
        cout << "Error: Function:excepted '('" << endl;
        exit(1);
    }
    skip();
    if (match('{'))
    {
        sentence();
        skip();
        if (!match('}'))
        {
            cout << "on line:" << line << endl;
            cout << "Error: Function:excepted '}'" << endl;
            exit(1);
        }
    }
    else
    {
        cout << "on line:" << line << endl;

        cout << "Error: Function:excepted '{'" << endl;
        exit(1);
    }

    // 如果函数没有return语句，添加默认返回
    if (!hasReturn)
    {
        emit("RET", "_", "_", "_");
    }
}

void ExpressionAnalyzer::matchType(char c)
{
    if (!match(c))
    {
        cout << "on line:" << line << endl;

        cout << "Error: excepted correct Type" << endl;
        exit(1);
    }
}

void ExpressionAnalyzer::type()
{
    // int char float double void
    if (match('i'))
    {
        matchType('n');
        matchType('t');
        currentType = "int";
    }
    else if (match('c'))
    {
        matchType('h');
        matchType('a');
        matchType('r');
        currentType = "char";
    }
    else if (match('f'))
    {
        matchType('l');
        matchType('o');
        matchType('a');
        matchType('t');
        currentType = "float";
    }
    else if (match('d'))
    {
        matchType('o');
        matchType('u');
        matchType('b');
        matchType('l');
        matchType('e');
        currentType = "double";
    }
    else if (match('v'))
    {
        matchType('o');
        matchType('i');
        matchType('d');
        currentType = "void";
    }
    else
    {
        cout << "on line:" << line << endl;

        cout << "Error: excepted correct Type" << endl;
        exit(1);
    }
}

string ExpressionAnalyzer::var(bool isPron)
{
    skip();
    string varName = "";
    if (current == '_' || isalnum(current))
    {
        varName += current;
        index++;
        while (index < expression.size() && (current == '_' || isalnum(current)))
        {
            varName += current;
            index++;
        }
    }
    else
    {
        cout << "on line:" << line << endl;

        cout << "Error: excepted correct Variable" << endl;
        exit(1);
    }
    if (match('['))
    {
        skip();
        string indexTemp = expr();
        skip();
        if (!match(']'))
        {
            cout << "on line:" << line << endl;

            cout << "Error: excepted ']'" << endl;
            exit(1);
        }
        // 生成数组地址计算四元式
        string temp = newTemp();
        emit("ARRAY_ADDR", varName, indexTemp, temp);
        return temp;
    }
    if (declaredVars.find(varName) == declaredVars.end() && isPron == 0)
    {
        cout << "on line:" << line << endl;

        cout << "Error: Variable '" << varName << "' is not defined" << endl;
        exit(1);
    }
    if (declaredVars.find(varName) != declaredVars.end() && isPron == 1)
    {
        cout << "on line:" << line << endl;

        cout << "Error: Variable '" << varName << "' has been defined" << endl;
        exit(1);
    }
    return varName;
}

string ExpressionAnalyzer::expr()
{
    skip();
    string temp1 = term();
    skip();
    return expr_prime(temp1);
}

string ExpressionAnalyzer::expr_prime(string temp1)
{
    while (index < expression.size() && (current == '+' || current == '-'))
    {
        char op = current;
        index++;
        string temp2 = term();
        string newTempVar = newTemp();
        emit(string(1, op), temp1, temp2, newTempVar);
        temp1 = newTempVar;
    }
    return temp1;
}

string ExpressionAnalyzer::term()
{
    skip();
    string temp1 = factor();
    skip();
    return term_prime(temp1);
}

string ExpressionAnalyzer::term_prime(string temp1)
{
    while (index < expression.size() && (current == '*' || current == '/'))
    {
        char op = current;
        index++;
        string temp2 = factor();
        string newTempVar = newTemp();
        emit(string(1, op), temp1, temp2, newTempVar);
        temp1 = newTempVar;
    }
    return temp1;
}

string ExpressionAnalyzer::factor()
{
    skip();
    if (current == '(')
    {
        index++;
        string exprTemp = expr();
        if (current == ')')
        {
            index++;
            return exprTemp;
        }
        else
        {
            cout << "on line:" << line << endl;

            cout << "Error: Excepted: ')'" << endl;
            exit(1);
        }
    }
    // 变量
    else if (isalpha(current))
    {
        string varName = "";
        while (index < expression.size() && isalnum(current))
        {
            varName += current;
            index++;
        }
        if (declaredVars.find(varName) == declaredVars.end())
        {
            cout << "on line:" << line << endl;

            cout << "Error: Variable '" << varName << "' is not defined" << endl;
            exit(1);
        }
        return varName;
    }
    // 数字
    else if (isdigit(current))
    {
        string num = "";
        while (index < expression.size() && isdigit(current))
        {
            num += current;
            index++;
        }
        return num;
    }
    else
    {
        cout << "on line:" << line << endl;

        cout << "Error: Excepted: Factor" << endl;
        exit(1);
    }
    return "";
}

void ExpressionAnalyzer::pron()
{
    type();
    string varName = var(1);
    declaredVars.insert(varName);

    // 将形参加入符号表 (默认作为普通变量v)
    symbolVector.push_back({ varName, currentType, 'v', addr });
    addr += typeSize(currentType);

    skip();
    if (match('='))
    {
        skip();
        // 多个数据
        if (match('{'))
        {
            string temp = expr();
            // 生成数组初始化四元式
            emit("INIT_ARRAY", varName, temp, "_");
            while (match(','))
            {
                temp = expr();
                emit("INIT_ARRAY", varName, temp, "_");
            }
            if (!match('}'))
            {
                cout << "on line:" << line << endl;

                cout << "Error: Excepted '}' in initializer list" << endl;
                exit(1);
            }
        }
        // 表达式
        else
        {
            string temp = expr();
            emit("=", temp, "_", varName);
        }
    }
}

void ExpressionAnalyzer::declaration()
{
    pron();
    skip();
    if (!match(';'))
    {
        cout << "on line:" << line << endl;

        cout << "Error: Excepted: ';'" << endl;
        exit(1);
    }
}

string ExpressionAnalyzer::rightValue()
{
    skip();
    if (match('{'))
    {
        skip();
        // <多个数据> -> <数字> <数字闭包>
        if (!isdigit(current))
        {
            cout << "on line:" << line << endl;

            cout << "Error: Excepted digit in initializer list" << endl;
            exit(1);
        }
        string num = "";
        while (isdigit(current))
        {
            num += current;
            index++;
        }
        string temp = newTemp();
        emit("INIT_LIST", num, "_", temp);
        skip();
        while (match(','))
        {
            skip();
            if (!isdigit(current))
            {
                cout << "on line:" << line << endl;

                cout << "Error: Excepted digit after ',' in initializer list" << endl;
                exit(1);
            }
            num = "";
            while (isdigit(current))
            {
                num += current;
                index++;
            }
            emit("ADD_TO_LIST", temp, num, temp);
            skip();
        }
        if (!match('}'))
        {
            cout << "on line:" << line << endl;

            cout << "Error: Excepted '}' in initializer list" << endl;
            exit(1);
        }
        return temp;
    }
    else
    {
        return expr();
    }
}

void ExpressionAnalyzer::argumentList()
{
    skip();
    if (isalpha(current) || isdigit(current) || current == '"')
    {
        argument();
        skip();
        while (match(','))
        {
            argument();
            skip();
        }
    }
}

void ExpressionAnalyzer::argument()
{
    if (isalpha(current) || current == '_')
    {
        string argName = var();
        emit("PARAM", argName, "_", "_");
    }
    else if (isdigit(current))
    {
        string num = "";
        while (isdigit(current))
        {
            num += current;
            index++;
        }
        emit("PARAM", num, "_", "_");
    }
    else if (current == '"')
    {
        string str = "\"";
        index++;
        while (index < expression.size() && current != '"')
        {
            str += current;
            index++;
        }
        if (!match('"'))
        {
            cout << "on line:" << line << endl;

            cout << "Error: String not closed" << endl;
            exit(1);
        }
        str += "\"";
        emit("PARAM", str, "_", "_");
    }
    else
    {
        cout << "on line:" << line << endl;

        cout << "Error: Excepted argument" << endl;
        exit(1);
    }
}

void ExpressionAnalyzer::assignOrCall()
{
    string varName = var();
    skip();
    if (match('='))
    {
        skip();
        string temp = rightValue();
        skip();
        if (!match(';'))
        {
            cout << "on line:" << line << endl;

            cout << "Error: Excepted: ';'" << endl;
            exit(1);
        }
        // 生成赋值四元式
        emit("=", temp, "_", varName);
    }
    else if (match('('))
    {
        argumentList();
        skip();
        if (!match(')'))
        {
            cout << "on line:" << line << endl;

            cout << "Error: Excepted: ')'" << endl;
            exit(1);
        }
        skip();
        if (!match(';'))
        {
            cout << "on line:" << line << endl;

            cout << "Error: Excepted: ';'" << endl;
            exit(1);
        }
        // 生成函数调用四元式
        emit("CALL", varName, "_", "_");
    }
    else
    {
        cout << "on line:" << line << endl;

        cout << "Error: Excepted '=' or '('" << endl;
        exit(1);
    }
}

int ExpressionAnalyzer::testToken()
{
    int tmpIndex = index;
    skip();
    string token = "";
    while (tmpIndex < expression.size() && isalpha(expression[tmpIndex]))
    {
        token += expression[tmpIndex];
        tmpIndex++;
    }
    if (token == "int" || token == "char" || token == "float" || token == "double" || token == "void")
    {
        return 1; // 类型
    }
    else if (token == "while")
    {
        return 2; // while 循环
    }
    else if (token == "if")
    {
        return 3; // if 条件
    }
    else if (token == "return")
    {
        return 4; // return 语句
    }
    else
    {
        return 0; // 未知或赋值语句
    }
}

string ExpressionAnalyzer::logicExpr()
{
    string left = expr();
    skip();
    string op = logicOp();
    skip();
    string right = expr();
    skip();

    // 生成比较四元式
    string temp = newTemp();
    emit(op, left, right, temp);

    while (isLogicOp())
    {
        op = logicOp();
        skip();
        right = expr();
        skip();
        string newTempVar = newTemp();
        emit(op, temp, right, newTempVar);
        temp = newTempVar;
    }
    return temp;
}

bool ExpressionAnalyzer::isLogicOp()
{
    return (index < expression.size() &&
        (current == '<' || current == '>' ||
            (current == '=' && index + 1 < expression.size() && expression[index + 1] == '=') ||
            (current == '!' && index + 1 < expression.size() && expression[index + 1] == '=')));
}

string ExpressionAnalyzer::logicOp()
{
    if (current == '<')
    {
        index++;
        return "<";
    }
    else if (current == '>')
    {
        index++;
        return ">";
    }
    else if (current == '=' && index + 1 < expression.size() && expression[index + 1] == '=')
    {
        index += 2;
        return "==";
    }
    else if (current == '!' && index + 1 < expression.size() && expression[index + 1] == '=')
    {
        index += 2;
        return "!=";
    }
    else
    {
        cout << "on line:" << line << endl;

        cout << "Error: Excepted logic operator" << endl;
        exit(1);
    }
    return "";
}

void ExpressionAnalyzer::whileStmt()
{
    match('w');
    match('h');
    match('i');
    match('l');
    match('e');
    skip();
    if (!match('('))
    {
        cout << "on line:" << line << endl;

        cout << "Error: While: excepted '('" << endl;
        exit(1);
    }

    string startLabel = newLabel();
    string endLabel = newLabel();

    // 循环开始标签
    emit("LABEL", startLabel, "_", "_");

    string condTemp = logicExpr();
    skip();
    if (!match(')'))
    {
        cout << "on line:" << line << endl;

        cout << "Error: While: excepted ')'" << endl;
        exit(1);
    }
    skip();

    // 条件为假跳转到结束
    emit("JZ", condTemp, endLabel, "_");

    if (!match('{'))
    {
        cout << "on line:" << line << endl;

        cout << "Error: While: excepted '{'" << endl;
        exit(1);
    }
    sentence();
    skip();
    if (!match('}'))
    {
        cout << "on line:" << line << endl;

        cout << "Error: While: excepted '}'" << endl;
        exit(1);
    }

    // 跳回循环开始
    emit("JMP", startLabel, "_", "_");

    // 循环结束标签
    emit("LABEL", endLabel, "_", "_");
}

void ExpressionAnalyzer::ifStmt()
{
    match('i');
    match('f');
    skip();
    if (!match('('))
    {
        cout << "on line:" << line << endl;

        cout << "Error: If: excepted '('" << endl;
        exit(1);
    }
    string condTemp = logicExpr();
    skip();
    if (!match(')'))
    {
        cout << "on line:" << line << endl;

        cout << "Error: If: excepted ')'" << endl;
        exit(1);
    }
    skip();

    string elseLabel = newLabel();
    string endLabel = newLabel();

    // 条件为假跳转到else
    emit("JZ", condTemp, elseLabel, "_");

    if (!match('{'))
    {
        cout << "on line:" << line << endl;

        cout << "Error: If: excepted '{'" << endl;
        exit(1);
    }
    sentence();
    skip();
    if (!match('}'))
    {
        cout << "on line:" << line << endl;

        cout << "Error: If: excepted '}'" << endl;
        exit(1);
    }

    // 跳过else部分
    emit("JMP", endLabel, "_", "_");

    // else标签
    emit("LABEL", elseLabel, "_", "_");

    skip();
    if (match('e'))
    { // else
        match('l');
        match('s');
        match('e');
        skip();
        if (!match('{'))
        {
            cout << "on line:" << line << endl;

            cout << "Error: Else: excepted '{'" << endl;
            exit(1);
        }
        sentence();
        skip();
        if (!match('}'))
        {
            cout << "on line:" << line << endl;

            cout << "Error: Else: excepted '}'" << endl;
            exit(1);
        }
    }

    // 结束标签
    emit("LABEL", endLabel, "_", "_");
}

void ExpressionAnalyzer::returnStmt()
{
    match('r');
    match('e');
    match('t');
    match('u');
    match('r');
    match('n');
    skip();
    string retValue = factor();
    skip();
    if (!match(';'))
    {
        cout << "on line:" << line << endl;

        cout << "Error: Return: excepted ';'" << endl;
        exit(1);
    }

    // 生成返回四元式
    emit("RET", retValue, "_", "_");
    hasReturn = true;
}

void ExpressionAnalyzer::sentence()
{
    skip();
    while (index < expression.size() && current != '}')
    {
        int tmp = testToken();
        if (tmp == 1)
        { // 声明语句
            declaration();
        }
        else if (tmp == 2)
        { // while
            whileStmt();
        }
        else if (tmp == 3)
        { // if
            ifStmt();
        }
        else if (tmp == 4)
        { // return
            returnStmt();
        }
        else if (isalpha(current) || current == '_')
        { // 赋值或函数调用
            assignOrCall();
        }
        else
        {
            break; // 语句块结束
        }
        skip();
    }
}

bool ExpressionAnalyzer::analyze()
{
    try
    {
        skip();
        fun(); // 只分析一个函数定义
        skip();
        if (index < expression.size())
        {

            cout << "Error: Extra content after function definition" << endl;
            return false;
        }
        cout << "Syntax Correct" << endl;
        printQuads();       // 打印生成的四元式
        printSymbolTable(); // 打印符号表
        return true;
    }
    catch (...)
    {
        // 错误已在各处输出
        return false;
    }
}

void ExpressionAnalyzer::printSymbolTable()
{
    FILE* file;
    if (freopen_s(&file, "symbol_table.txt", "w", stdout) != 0)
    {
        cerr << "Error opening file symbol_table.txt" << endl;
        return;
    }

    // 打印表头
    cout << "NAME,TYPE,CAT,ADDR\n";
    for (auto& entry : symbolVector)
    {
        cout << entry.name << ","
            << entry.type << ","
            << entry.cat << ","
            << entry.addr << "\n";
    }

    fclose(file);
    freopen_s(&file, "CON", "w", stdout); // 恢复控制台输出
}

#undef current