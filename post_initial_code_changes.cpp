// Complete replacement blocks; merge into the original source.
// This excerpt bundle depends on unchanged compiler types and helpers.

#include <cmath>

// TokenType
enum TokenType {
    IF, THEN, ELSE, END, REPEAT, UNTIL, READ, WRITE,
    ASSIGN, EQUAL, LESS_THAN,
    PLUS, MINUS, INCREMENT, DECREMENT, TIMES, DIVIDE, POWER,
    SEMI_COLON,
    LEFT_PAREN, RIGHT_PAREN,
    LEFT_BRACE, RIGHT_BRACE,
    ID, NUM, REAL,
    ENDFILE, ERROR
};

// TokenTypeStr
const char *TokenTypeStr[] =
{
    "If", "Then", "Else", "End", "Repeat", "Until", "Read", "Write",
    "Assign", "Equal", "LessThan",
    "Plus", "Minus", "Increment", "Decrement", "Times", "Divide", "Power",
    "SemiColon",
    "LeftParen", "RightParen",
    "LeftBrace", "RightBrace",
    "ID", "Num", "Real",
    "EndFile", "Error"
};

// symbolic_tokens
const Token symbolic_tokens[] =
{
    Token(ASSIGN, ":="),
    Token(EQUAL, "="),
    Token(LESS_THAN, "<"),
    Token(INCREMENT, "++"),
    Token(INCREMENT, "+-"),
    Token(DECREMENT, "--"),
    Token(PLUS, "+"),
    Token(MINUS, "-"),
    Token(TIMES, "*"),
    Token(DIVIDE, "/"),
    Token(POWER, "^"),
    Token(SEMI_COLON, ";"),
    Token(LEFT_PAREN, "("),
    Token(RIGHT_PAREN, ")"),
    Token(LEFT_BRACE, "{"),
    Token(RIGHT_BRACE, "}")
};
const int num_symbolic_tokens =
    sizeof(symbolic_tokens) / sizeof(symbolic_tokens[0]);

// GetNextToken: complete numeric-literal branch
else if (IsDigit(s[0]))
{
    int j = 1;
    while (IsDigit(s[j])) j++;
    if (s[j] == '.')
    {
        j++;
        if (IsDigit(s[j]))
        {
            while (IsDigit(s[j])) j++;
            ptoken->type = REAL;
        }
        else
        {
            ptoken->type = ERROR;
        }
    }
    else
    {
        ptoken->type = NUM;
    }
    Copy(ptoken->str, s, j);
}

// ExprDataType, ExprDataTypeStr, and TreeNode
enum ExprDataType {
    VOID, INTEGER, BOOLEAN, REAL_TYPE
};

const char *ExprDataTypeStr[] =
{
    "Void", "Integer", "Boolean", "Real"
};

#define MAX_CHILDREN 3

struct TreeNode 
{
    TreeNode *child[MAX_CHILDREN];
    TreeNode *sibling;
    NodeKind node_kind;
    union {
        TokenType oper;
        int num;
        double real_num;
        char *id;
    };
    ExprDataType expr_data_type;
    int line_num;

    TreeNode()
    {
        int i;
        for (i = 0; i < MAX_CHILDREN; i++) child[i] = 0;
        sibling = 0;
        expr_data_type = VOID;
    }
};

// NewExpr
TreeNode *PowExpr(CompilerInfo *, ParseInfo *);

TreeNode *NewExpr(CompilerInfo *pci, ParseInfo *ppi)
{
    pci->debug_file.Out("Start NewExpr");

    if (ppi->next_token.type == NUM)
    {
        TreeNode *tree = new TreeNode;
        tree->node_kind = NUM_NODE;
        char *num_str = ppi->next_token.str;
        tree->num = 0;
        while (*num_str)
            tree->num = tree->num * 10 + ((*num_str++) - '0');
        tree->line_num = pci->in_file.cur_line_num;
        tree->expr_data_type = INTEGER;
        Match(pci, ppi, ppi->next_token.type);
        pci->debug_file.Out("End NewExpr");
        return tree;
    }

    if (ppi->next_token.type == REAL)
    {
        TreeNode *tree = new TreeNode;
        tree->node_kind = NUM_NODE;
        tree->real_num = atof(ppi->next_token.str);
        tree->line_num = pci->in_file.cur_line_num;
        tree->expr_data_type = REAL_TYPE;
        Match(pci, ppi, ppi->next_token.type);
        pci->debug_file.Out("End NewExpr");
        return tree;
    }

    if (ppi->next_token.type == ID)
    {
        TreeNode *tree = new TreeNode;
        tree->node_kind = ID_NODE;
        AllocateAndCopy(&tree->id, ppi->next_token.str);
        tree->line_num = pci->in_file.cur_line_num;
        Match(pci, ppi, ppi->next_token.type);
        pci->debug_file.Out("End NewExpr");
        return tree;
    }

    if (ppi->next_token.type == LEFT_PAREN)
    {
        Match(pci, ppi, LEFT_PAREN);
        TreeNode *tree = PowExpr(pci, ppi);
        Match(pci, ppi, RIGHT_PAREN);
        pci->debug_file.Out("End NewExpr");
        return tree;
    }

    throw 0;
    return 0;
}

// PowExpr
TreeNode *PowExpr(CompilerInfo *pci, ParseInfo *ppi)
{
    pci->debug_file.Out("Start PowExpr");
    TreeNode *tree = MathExpr(pci, ppi);
    while (ppi->next_token.type == INCREMENT ||
           ppi->next_token.type == DECREMENT)
    {
        TreeNode *new_tree = new TreeNode;
        new_tree->node_kind = OPER_NODE;
        new_tree->oper = ppi->next_token.type;
        new_tree->line_num = pci->in_file.cur_line_num;
        new_tree->child[0] = tree;
        Match(pci, ppi, ppi->next_token.type);
        new_tree->child[1] = MathExpr(pci, ppi);
        tree = new_tree;
    }
    pci->debug_file.Out("End PowExpr");
    return tree;
}

// Expr
TreeNode *Expr(CompilerInfo *pci, ParseInfo *ppi)
{
    pci->debug_file.Out("Start Expr");
    TreeNode *tree = PowExpr(pci, ppi);
    if (ppi->next_token.type == EQUAL ||
        ppi->next_token.type == LESS_THAN)
    {
        TreeNode *new_tree = new TreeNode;
        new_tree->node_kind = OPER_NODE;
        new_tree->oper = ppi->next_token.type;
        new_tree->line_num = pci->in_file.cur_line_num;
        new_tree->child[0] = tree;
        Match(pci, ppi, ppi->next_token.type);
        new_tree->child[1] = PowExpr(pci, ppi);
        pci->debug_file.Out("End Expr");
        return new_tree;
    }
    pci->debug_file.Out("End Expr");
    return tree;
}

// PrintTree: complete output-selection chain
if (node->node_kind == OPER_NODE)
    printf("[%s]", TokenTypeStr[node->oper]);
else if (node->node_kind == NUM_NODE &&
         node->expr_data_type == REAL_TYPE)
    printf("[%g]", node->real_num);
else if (node->node_kind == NUM_NODE)
    printf("[%d]", node->num);
else if (node->node_kind == ID_NODE || node->node_kind == READ_NODE ||
         node->node_kind == ASSIGN_NODE)
    printf("[%s]", node->id);

// LineLocation, VariableInfo, and SymbolTable
const int SYMBOL_HASH_SIZE = 10007;

struct LineLocation {
    int line_num;
    LineLocation *next;
};

struct VariableInfo {
    char *name;
    int memloc;
    ExprDataType data_type;
    LineLocation *head_line;
    LineLocation *tail_line;
    VariableInfo *next_var;
};

struct SymbolTable {
    int num_vars;
    VariableInfo *var_info[SYMBOL_HASH_SIZE];

    SymbolTable()
    {
        num_vars = 0;
        int i;
        for (i = 0; i < SYMBOL_HASH_SIZE; i++)
        {
            var_info[i] = 0;
        }
    }

    int Hash(const char *name)
    {
        int i, len = strlen(name);
        int hash_val = 11;
        for (i = 0; i < len; i++)
        {
            hash_val = (hash_val * 17 + (int)name[i]) % SYMBOL_HASH_SIZE;
        }
        return hash_val;
    }

    VariableInfo *Find(const char *name)
    {
        int h = Hash(name);
        VariableInfo *cur = var_info[h];
        while (cur)
        {
            if (Equals(name, cur->name)) return cur;
            cur = cur->next_var;
        }
        return 0;
    }

    void Insert(const char *name, int line_num)
    {
        LineLocation *lineloc = new LineLocation;
        lineloc->line_num = line_num;
        lineloc->next = 0;
        int h = Hash(name);
        VariableInfo *prev = 0;
        VariableInfo *cur = var_info[h];
        while (cur)
        {
            if (Equals(name, cur->name))
            {
                cur->tail_line->next = lineloc;
                cur->tail_line = lineloc;
                return;
            }
            prev = cur;
            cur = cur->next_var;
        }

        VariableInfo *vi = new VariableInfo;
        vi->head_line = vi->tail_line = lineloc;
        vi->next_var = 0;
        vi->memloc = num_vars++;
        vi->data_type = INTEGER;
        AllocateAndCopy(&vi->name, name);
        if (!prev) var_info[h] = vi;
        else prev->next_var = vi;
    }

    ExprDataType GetType(const char *name)
    {
        VariableInfo *vi = Find(name);
        return vi ? vi->data_type : VOID;
    }

    void SetType(const char *name, ExprDataType type)
    {
        VariableInfo *vi = Find(name);
        if (vi) vi->data_type = type;
    }

    void Print()
    {
        int i;
        for (i = 0; i < SYMBOL_HASH_SIZE; i++)
        {
            VariableInfo *curv = var_info[i];
            while (curv)
            {
                printf("[Var=%s][Mem=%d][Type=%s]", curv->name, curv->memloc,
                       ExprDataTypeStr[curv->data_type]);
                LineLocation *curl = curv->head_line;
                while (curl)
                {
                    printf("[Line=%d]", curl->line_num);
                    curl = curl->next;
                }
                printf("\n");
                curv = curv->next_var;
            }
        }
    }

    void Destroy()
    {
        int i;
        for (i = 0; i < SYMBOL_HASH_SIZE; i++)
        {
            VariableInfo *curv = var_info[i];
            while (curv)
            {
                LineLocation *curl = curv->head_line;
                while (curl)
                {
                    LineLocation *pl = curl;
                    curl = curl->next;
                    delete pl;
                }
                VariableInfo *p = curv;
                curv = curv->next_var;
                delete p;
            }
            var_info[i] = 0;
        }
    }
};

// TypeError and Analyze
bool has_type_error = false;

void TypeError(int line_num, const char *msg, const char *name = "")
{
    printf("ERROR line %d: %s %s\n", line_num, msg, name);
    has_type_error = true;
}

void Analyze(TreeNode *node, SymbolTable *symbol_table)
{
    int i;
    bool first_assign =
        node->node_kind == ASSIGN_NODE && !symbol_table->Find(node->id);
    if (node->node_kind == ID_NODE || node->node_kind == READ_NODE ||
        node->node_kind == ASSIGN_NODE)
        symbol_table->Insert(node->id, node->line_num);

    for (i = 0; i < MAX_CHILDREN; i++)
        if (node->child[i]) Analyze(node->child[i], symbol_table);

    if (node->node_kind == OPER_NODE)
    {
        ExprDataType left = node->child[0]->expr_data_type;
        ExprDataType right = node->child[1]->expr_data_type;
        if (left != right && left != VOID && right != VOID)
            TypeError(node->line_num, "Integer and Real mixed by operator",
                      TokenTypeStr[node->oper]);
        if (node->oper == EQUAL || node->oper == LESS_THAN)
            node->expr_data_type = BOOLEAN;
        else
            node->expr_data_type = left == right ? left : VOID;
    }
    else if (node->node_kind == ID_NODE)
    {
        node->expr_data_type = symbol_table->GetType(node->id);
    }

    if (node->node_kind == ASSIGN_NODE)
    {
        ExprDataType value = node->child[0]->expr_data_type;
        if (first_assign && value == REAL_TYPE)
            symbol_table->SetType(node->id, REAL_TYPE);
        if (value == BOOLEAN)
            TypeError(node->line_num, "cannot assign a Boolean to variable",
                      node->id);
        else if (value == REAL_TYPE &&
                 symbol_table->GetType(node->id) == INTEGER)
            TypeError(node->line_num,
                      "cannot assign a Real to Integer variable", node->id);
    }
    if (node->node_kind == IF_NODE &&
        node->child[0]->expr_data_type != BOOLEAN)
        TypeError(node->line_num, "If test must be Boolean");
    if (node->node_kind == REPEAT_NODE &&
        node->child[1]->expr_data_type != BOOLEAN)
        TypeError(node->child[1]->line_num,
                  "Repeat test must be Boolean");
    if (node->node_kind == WRITE_NODE &&
        node->child[0]->expr_data_type == BOOLEAN)
        TypeError(node->line_num, "Write works only for Integer or Real");
    if (node->sibling) Analyze(node->sibling, symbol_table);
}

// Evaluate
double Evaluate(TreeNode *node, SymbolTable *symbol_table, double *variables)
{
    if (node->node_kind == NUM_NODE && node->expr_data_type == REAL_TYPE)
        return node->real_num;
    if (node->node_kind == NUM_NODE) return node->num;
    if (node->node_kind == ID_NODE)
        return variables[symbol_table->Find(node->id)->memloc];

    double a = Evaluate(node->child[0], symbol_table, variables);
    double b = Evaluate(node->child[1], symbol_table, variables);
    if (node->oper == EQUAL) return a == b;
    if (node->oper == LESS_THAN) return a < b;
    if (node->oper == PLUS) return a + b;
    if (node->oper == MINUS) return a - b;
    if (node->oper == INCREMENT) return (a + b) * (a + b);
    if (node->oper == DECREMENT) return (a - b) * (a - b);
    if (node->oper == TIMES) return a * b;
    if (node->oper == DIVIDE)
    {
        if (node->expr_data_type == INTEGER) return (int)a / (int)b;
        return a / b;
    }
    if (node->oper == POWER)
    {
        if (node->expr_data_type == INTEGER)
            return Power((int)a, (int)b);
        return pow(a, b);
    }
    throw 0;
    return 0;
}

// Both RunProgram overloads
void RunProgram(TreeNode *node, SymbolTable *symbol_table, double *variables)
{
    if (node->node_kind == IF_NODE)
    {
        int cond = Evaluate(node->child[0], symbol_table, variables);
        if (cond) RunProgram(node->child[1], symbol_table, variables);
        else if (node->child[2])
            RunProgram(node->child[2], symbol_table, variables);
    }
    if (node->node_kind == ASSIGN_NODE)
    {
        double v = Evaluate(node->child[0], symbol_table, variables);
        variables[symbol_table->Find(node->id)->memloc] = v;
    }
    if (node->node_kind == READ_NODE)
    {
        VariableInfo *vi = symbol_table->Find(node->id);
        char str[64] = "", *end;
        printf("Enter %s: ", node->id);
        scanf("%63s", str);
        variables[vi->memloc] = vi->data_type == INTEGER
            ? strtol(str, &end, 10)
            : strtod(str, &end);
        if (end == str || *end)
        {
            printf("ERROR line %d: %s expects %s input\n", node->line_num,
                   vi->name, ExprDataTypeStr[vi->data_type]);
            exit(1);
        }
    }
    if (node->node_kind == WRITE_NODE)
    {
        double v = Evaluate(node->child[0], symbol_table, variables);
        printf("Val: %.15g\n", v);
    }
    if (node->node_kind == REPEAT_NODE)
    {
        do
        {
            RunProgram(node->child[0], symbol_table, variables);
        } while (!Evaluate(node->child[1], symbol_table, variables));
    }
    if (node->sibling) RunProgram(node->sibling, symbol_table, variables);
}

void RunProgram(TreeNode *syntax_tree, SymbolTable *symbol_table)
{
    int i;
    double *variables = new double[symbol_table->num_vars];
    for (i = 0; i < symbol_table->num_vars; i++)
    {
        variables[i] = 0;
    }
    RunProgram(syntax_tree, symbol_table, variables);
    delete[] variables;
}

// StartCompiler run guard
if (!has_type_error) RunProgram(syntax_tree, &symbol_table);
