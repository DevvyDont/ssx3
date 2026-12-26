#include "common.h"
#include "eevarargs.h"
#include "input/inputpad.h"
#include "input/inputparse.h"
#include "input/inputparsetext.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "ealib/hlsfile.h"
#include "eefpu.h"
#include "libc.h"
#include "minmax.h"

//100%
INCLUDE_ASM("input/inputparse", __15cInputMapParserPCci);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cInputMapParser::cInputMapParser(const char* file, int length)
{
    FileLength = length;
    File = (const unsigned char*)file;
    FilePointer = (const unsigned char*)file;
    NumIdentifiers = 0;
    LineNumber = 1;
    IsLineStart = true;
    FileName[0] = 0;
    ErrorFlag = false;
    NumFreeRegisters = 0;
    // The last one pushed is the first one used. Register 0 stays out: it holds a statement's result.
    for (int i = kNumTempRegisters - 1; i > 0; i--) {
        FreeRegisters[NumFreeRegisters++] = i;
    }
    FreeParseNodes = &ParseNodes[0];
    for (int i = 1; i < kNumParseNodes; i++) {
        ParseNodes[i - 1].Next = &ParseNodes[i];
    }
    ParseNodes[kNumParseNodes - 1].Next = 0;
    parseFile();
}
#endif

//100%
INCLUDE_ASM("input/inputparse", error__15cInputMapParserPCce);
#ifdef SKIP_ASM
// Notes a mistake in the script. The message, with its file and line, is only built: retail prints it nowhere.
void cInputMapParser::error(const char* fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf + sprintf(buf, "%s(%d): ", FileName, LineNumber), fmt, ap);
    va_end(ap);
    ErrorFlag = true;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", skipPastSemicolon__15cInputMapParser);
#ifdef SKIP_ASM
// After a mistake: goes on behind the statement's end.
void cInputMapParser::skipPastSemicolon()
{
    while (CurrentToken != kTokenSemicolon && CurrentToken != kTokenEOF) {
        readToken();
    }
    readToken();
}
#endif

//100%
INCLUDE_ASM("input/inputparse", newParseNode__15cInputMapParser);
#ifdef SKIP_ASM
// A cleared node from the pool. It does not look whether the pool is empty.
tParseNode* cInputMapParser::newParseNode()
{
    tParseNode* node = FreeParseNodes;
    FreeParseNodes = node->Next;
    memset(node, 0, sizeof(tParseNode));
    return node;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", freeParseNode__15cInputMapParserP10tParseNode);
#ifdef SKIP_ASM
// Puts a node and all below it back into the pool. The operands of pow and atan2 are forgotten and stay taken.
void cInputMapParser::freeParseNode(tParseNode* node)
{
    if (node == 0) {
        return;
    }
    switch (node->Type) {
    case kNodeNeg:
    case kNodeNot:
    case kNodeAtan:
    case kNodeSin:
    case kNodeCos:
    case kNodeExp:
    case kNodeLog:
    case kNodeFloor:
    case kNodeCeil:
    case kNodeAbs:
    case kNodeSqrt:
    case kNodeMinRadian:
        freeParseNode(node->Operand1);
        break;
    case kNodeOr:
    case kNodeAnd:
    case kNodeGR:
    case kNodeGE:
    case kNodeLS:
    case kNodeLE:
    case kNodeEQ:
    case kNodeNE:
    case kNodeAdd:
    case kNodeSub:
    case kNodeMul:
    case kNodeDiv:
    case kNodeMax:
    case kNodeMin:
        freeParseNode(node->Operand1);
        freeParseNode(node->Operand2);
        break;
    case kNodeSelection:
        freeParseNode(node->Operand1);
        freeParseNode(node->Operand2);
        freeParseNode(node->Operand3);
        break;
    case kNodeNull:
    case kNodeReference:
    case kNodeButton:
    case kNodeConfig:
    case kNodeConstant:
    case kNodePow:
    case kNodeAtan2:
        break;
    }
    node->Next = FreeParseNodes;
    FreeParseNodes = node;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", lookupButtonName__15cInputMapParserPCc);
#ifdef SKIP_ASM
// The number in "buttonN", -1 for any other name.
int cInputMapParser::lookupButtonName(const char* name)
{
    if (strncasecmp(name, "button", 6) == 0) {
        const char* p = name + 6;
        if (isDigit(*p)) {
            int button = *p++ - '0';
            while (isDigit(*p)) {
                button = button * 10 + (*p++ - '0');
            }
            // The bound is that of the button registers, six for each button: 154 was meant.
            if (!isAlpha(*p) && *p != '_' && button < kNumInputButtons * kButtonModifier_Num) {
                return button;
            }
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", lookupModifierName__15cInputMapParserPCc);
#ifdef SKIP_ASM
// What may follow a button's name and a dot; kButtonModifier_Num for a name that is none.
eButtonModifiers cInputMapParser::lookupModifierName(const char* name)
{
    if (strcasecmp(name, "value") == 0) {
        return kButtonModifier_Value;
    }
    if (strcasecmp(name, "held") == 0) {
        return kButtonModifier_Held;
    }
    if (strcasecmp(name, "pressed") == 0) {
        return kButtonModifier_Pressed;
    }
    if (strcasecmp(name, "released") == 0) {
        return kButtonModifier_Released;
    }
    if (strcasecmp(name, "repeat") == 0) {
        return kButtonModifier_Repeat;
    }
    return kButtonModifier_Num;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", lookupConfigName__15cInputMapParserPCc);
#ifdef SKIP_ASM
// The values the caller passes to a map: "padtype" is 0, "arg0" to "arg7" are 1 to 8, "config0" to "config22" follow.
// -1 for any other name.
int cInputMapParser::lookupConfigName(const char* name)
{
    if (strcasecmp(name, "padtype") == 0) {
        return kConfig_PadType;
    }
    if (strncasecmp(name, "arg", 3) == 0) {
        const char* p = name + 3;
        if (isDigit(*p)) {
            int arg = *p++ - '0';
            while (isDigit(*p)) {
                arg = arg * 10 + (*p++ - '0');
            }
            if (!isAlpha(*p) && *p != '_' && arg < kNumArgs) {
                return kConfig_FirstArg + arg;
            }
        }
    }
    if (strncasecmp(name, "config", 6) == 0) {
        const char* p = name + 6;
        if (isDigit(*p)) {
            int config = *p++ - '0';
            while (isDigit(*p)) {
                config = config * 10 + (*p++ - '0');
            }
            if (!isAlpha(*p) && *p != '_' && config < kNumConfigRegisters - kConfig_FirstConfig) {
                return kConfig_FirstConfig + config;
            }
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", lookupIdentifierName__15cInputMapParserPCc);
#ifdef SKIP_ASM
tIdentifier* cInputMapParser::lookupIdentifierName(const char* name)
{
    for (int i = 0; i < NumIdentifiers; i++) {
        if (strcasecmp(name, Identifiers[i].Name) == 0) {
            return &Identifiers[i];
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", configToRegister__15cInputMapParseri);
#ifdef SKIP_ASM
int cInputMapParser::configToRegister(int config)
{
    return kFirstConfigRegister + config;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", buttonToRegister__15cInputMapParserii);
#ifdef SKIP_ASM
int cInputMapParser::buttonToRegister(int button, int modifier)
{
    return button * kButtonModifier_Num + modifier + kFirstButtonRegister;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", readToken__15cInputMapParser);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Adds a character to the token's text. A token that is too long is an error, but its characters are still written.
#define ADD_TOKEN_CHAR(c, message)                    \
    if (p - TokenText >= (int)sizeof(TokenText) - 1) { \
        *p = 0;                                       \
        error(message);                               \
        CurrentToken = kTokenError;                   \
    }                                                 \
    *p++ = c;                                         \
    readChar();

// Reads the script's next token, past blanks, "//" comments and the preprocessor's `# LINE "FILE"` lines.
void cInputMapParser::readToken()
{
    int c;
    do {
        c = getChar(0);
        if (c == '\n') {
            readChar();
            IsLineStart = true;
            LineNumber++;
        } else if (c == '#' && IsLineStart) {
            readChar();
            while (isSpace(getChar(0)) && getChar(0) != kEndOfText && getChar(0) != '\n') {
                readChar();
            }
            if (!isDigit(getChar(0))) {
                error(str_malformed_pre_processor_line);
                while (getChar(0) != '\n' && getChar(0) != kEndOfText) {
                    readChar();
                }
            } else {
                LineNumber = 0;
                while (isDigit(getChar(0))) {
                    LineNumber = LineNumber * 10 + (getChar(0) - '0');
                    readChar();
                }
                while (isSpace(getChar(0)) && getChar(0) != kEndOfText && getChar(0) != '\n') {
                    readChar();
                }
                if (getChar(0) != '"') {
                    error(str_malformed_pre_processor_line);
                    while (getChar(0) != '\n' && getChar(0) != kEndOfText) {
                        readChar();
                    }
                    c = ' ';
                } else {
                    readChar();
                    char* p = FileName;
                    int len = 0;
                    while (true) {
                        if (getChar(0) == '\n' || getChar(0) == kEndOfText) {
                            error(str_malformed_pre_processor_line);
                            readChar();
                            break;
                        }
                        if (getChar(0) == '"') {
                            readChar();
                            break;
                        }
                        if (len < (int)sizeof(FileName) - 1) {
                            *p++ = getChar(0);
                            len++;
                        }
                        readChar();
                    }
                    *p = 0;
                    while (isSpace(getChar(0)) && getChar(0) != kEndOfText && getChar(0) != '\n') {
                        readChar();
                    }
                    if (getChar(0) != '\n') {
                        error(str_malformed_pre_processor_line);
                        while (isSpace(getChar(0)) && getChar(0) != kEndOfText && getChar(0) != '\n') {
                            readChar();
                        }
                    } else {
                        readChar();
                    }
                    c = getChar(0);
                }
            }
        } else if (c == '/' && getChar(1) == '/') {
            readChar();
            readChar();
            while (getChar(0) != '\n' && getChar(0) != kEndOfText) {
                readChar();
            }
            IsLineStart = false;
            c = ' ';
        } else if (isSpace(c)) {
            readChar();
        }
    } while (isSpace(c));

    char* p = TokenText;
    IsLineStart = false;
    c = getChar(0);
    *p++ = c;
    if (c == kEndOfText) {
        readChar();
        *p = 0;
        CurrentToken = kTokenEOF;
        return;
    }
    if (c == '!') {
        readChar();
        c = getChar(0);
        if (c == '=') {
            *p++ = c;
            readChar();
            *p = 0;
            CurrentToken = kTokenNE;
        } else {
            *p = 0;
            CurrentToken = kTokenNot;
        }
    } else if (c == '+') {
        readChar();
        c = getChar(0);
        if (c == '+') {
            *p++ = c;
            readChar();
            *p = 0;
            error(str_Operator_plus_plus_not_defined);
            CurrentToken = kTokenError;
        } else {
            *p = 0;
            CurrentToken = kTokenPlus;
        }
    } else if (c == '-') {
        readChar();
        c = getChar(0);
        if (c == '+') { // copied from above: "--" was meant, and is read as two minus signs
            *p++ = c;
            readChar();
            *p = 0;
            error(str_Operator_plus_plus_not_defined);
            CurrentToken = kTokenError;
        } else {
            *p = 0;
            CurrentToken = kTokenMinus;
        }
    } else if (c == '.') {
        readChar();
        *p = 0;
        CurrentToken = kTokenPeriod;
    } else if (c == '*') {
        readChar();
        *p = 0;
        CurrentToken = kTokenMul;
    } else if (c == '/') {
        readChar();
        *p = 0;
        CurrentToken = kTokenDiv;
    } else if (c == '=') {
        readChar();
        c = getChar(0);
        if (c == '=') {
            *p++ = c;
            readChar();
            *p = 0;
            CurrentToken = kTokenEQ;
        } else {
            *p = 0;
            CurrentToken = kTokenAssign;
        }
    } else if (c == '<') {
        readChar();
        c = getChar(0);
        if (c == '=') {
            *p++ = c;
            readChar();
            *p = 0;
            CurrentToken = kTokenLE;
        } else {
            *p = 0;
            CurrentToken = kTokenLS;
        }
    } else if (c == '>') {
        readChar();
        c = getChar(0);
        if (c == '=') {
            *p++ = c;
            readChar();
            *p = 0;
            CurrentToken = kTokenGE;
        } else {
            *p = 0;
            CurrentToken = kTokenGR;
        }
    } else if (c == '&' && getChar(1) == '&') {
        readChar();
        *p++ = getChar(0);
        readChar();
        *p = 0;
        CurrentToken = kTokenAnd;
    } else if (c == '|' && getChar(1) == '|') {
        readChar();
        *p++ = getChar(0);
        readChar();
        *p = 0;
        CurrentToken = kTokenOr;
    } else if (c == '(') {
        readChar();
        *p = 0;
        CurrentToken = kTokenOpenBracket;
    } else if (c == ')') {
        readChar();
        *p = 0;
        CurrentToken = kTokenCloseBracket;
    } else if (c == ',') {
        readChar();
        *p = 0;
        CurrentToken = kTokenComma;
    } else if (c == '?') {
        readChar();
        *p = 0;
        CurrentToken = kTokenQuestion;
    } else if (c == ';') {
        readChar();
        *p = 0;
        CurrentToken = kTokenSemicolon;
    } else if (c == ':') {
        readChar();
        *p = 0;
        CurrentToken = kTokenColon;
    } else if (isAlpha(c)) {
        readChar();
        while (true) {
            c = getChar(0);
            if (!isAlpha(c) && !isDigit(c) && c != '_') {
                break;
            }
            ADD_TOKEN_CHAR(c, str_Identifer_exceeds_64_characters)
        }
        *p = 0;
        if (strcasecmp(TokenText, "max") == 0) {
            CurrentToken = kTokenMax;
        } else if (strcasecmp(TokenText, "min") == 0) {
            CurrentToken = kTokenMin;
        } else if (strcasecmp(TokenText, "pow") == 0) {
            CurrentToken = kTokenPow;
        } else if (strcasecmp(TokenText, "atan2") == 0) {
            CurrentToken = kTokenAtan2;
        } else if (strcasecmp(TokenText, "atan") == 0) {
            CurrentToken = kTokenAtan;
        } else if (strcasecmp(TokenText, "sin") == 0) {
            CurrentToken = kTokenSin;
        } else if (strcasecmp(TokenText, "cos") == 0) {
            CurrentToken = kTokenCos;
        } else if (strcasecmp(TokenText, "exp") == 0) {
            CurrentToken = kTokenExp;
        } else if (strcasecmp(TokenText, "log") == 0) {
            CurrentToken = kTokenLog;
        } else if (strcasecmp(TokenText, "floor") == 0) {
            CurrentToken = kTokenFloor;
        } else if (strcasecmp(TokenText, "ceil") == 0) {
            CurrentToken = kTokenCeil;
        } else if (strcasecmp(TokenText, "abs") == 0) {
            CurrentToken = kTokenAbs;
        } else if (strcasecmp(TokenText, "sqrt") == 0) {
            CurrentToken = kTokenSqrt;
        } else if (strcasecmp(TokenText, "minradian") == 0) {
            CurrentToken = kTokenMinRadian;
        } else {
            CurrentToken = kTokenIdent;
        }
    } else if (c == '+' || c == '-' || isDigit(c)) {
        // digits [. digits] [e [sign] digits] [f]. A sign never gets here, it was a token above.
        readChar();
        while (true) {
            c = getChar(0);
            if (!isDigit(c)) {
                break;
            }
            ADD_TOKEN_CHAR(c, str_Constant_exceeds_64_characters)
        }
        if (c == '.' || c == 'E' || c == 'e') {
            if (c == '.') {
                do {
                    ADD_TOKEN_CHAR(c, str_Constant_exceeds_64_characters)
                    c = getChar(0);
                } while (isDigit(c));
            }
            if (c == 'E' || c == 'e') {
                ADD_TOKEN_CHAR(c, str_Constant_exceeds_64_characters)
                c = getChar(0);
                if (c == '-' || c == '+') {
                    ADD_TOKEN_CHAR(c, str_Constant_exceeds_64_characters)
                    c = getChar(0);
                }
                if (!isDigit(c)) {
                    *p = 0;
                    error(str_Malformed_floating_point_constant);
                    CurrentToken = kTokenError;
                }
                do {
                    ADD_TOKEN_CHAR(c, str_Constant_exceeds_64_characters)
                    c = getChar(0);
                } while (isDigit(c));
            }
        }
        if (c == 'f') {
            readChar();
            c = getChar(0);
        }
        *p = 0;
        sscanf(TokenText, "%f", &TokenValue);
        CurrentToken = kTokenConstant;
        return;
    } else {
        error(str_Unexpected_character_in_input_pct_c, c);
        *p = 0;
        readChar();
        CurrentToken = kTokenError;
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseFile__15cInputMapParser);
#ifdef SKIP_ASM
void cInputMapParser::parseFile()
{
    readToken();
    while (CurrentToken != kTokenEOF) {
        parseStatement();
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseStatement__15cInputMapParser);
#ifdef SKIP_ASM
// name = expression;   It counts only when all of it was right.
void cInputMapParser::parseStatement()
{
    if (CurrentToken != kTokenIdent) {
        error(str_Expected_identifier_in_statement);
        skipPastSemicolon();
        return;
    }
    if (lookupButtonName(TokenText) >= 0) {
        error(str_Button_name_used_as_identifier_pct_s, TokenText);
        skipPastSemicolon();
        return;
    }
    if (lookupConfigName(TokenText) >= 0) {
        error(str_Config_name_used_as_identifier_pct_s, TokenText);
        skipPastSemicolon();
        return;
    }
    if (lookupIdentifierName(TokenText) != 0) {
        error(str_Duplicate_identifier_name_pct_s, TokenText);
        skipPastSemicolon();
        return;
    }
    tIdentifier* ident = &Identifiers[NumIdentifiers];
    CurrentIdentifier = ident;
    strcpy(ident->Name, TokenText);
    readToken();
    if (CurrentToken != kTokenAssign) {
        error(str_Expected_in_statement);
        skipPastSemicolon();
        return;
    }
    readToken();
    ident->Expression = parseExpression();
    if (ident->Expression == 0) {
        skipPastSemicolon();
        return;
    }
    if (CurrentToken != kTokenSemicolon) {
        error(str_Expected_to_end_statement);
        skipPastSemicolon();
        return;
    }
    readToken();
    NumIdentifiers++;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseExpression__15cInputMapParser);
#ifdef SKIP_ASM
// or [? expression : expression]. Like all the parse functions it returns 0 after a mistake, and does at once what can
// be done with constants.
tParseNode* cInputMapParser::parseExpression()
{
    tParseNode* cond = parseOr();
    if (cond == 0) {
        return 0;
    }
    if (CurrentToken != kTokenQuestion) {
        return cond;
    }
    readToken();
    tParseNode* op0 = parseExpression();
    if (op0 == 0) {
        freeParseNode(cond);
        return 0;
    }
    if (CurrentToken != kTokenColon) {
        error(str_Expected_in_expression_d);
        freeParseNode(cond);
        freeParseNode(op0);
        return 0;
    }
    readToken();
    tParseNode* op1 = parseExpression();
    if (op1 == 0) {
        freeParseNode(cond);
        freeParseNode(op0);
        return 0;
    }
    if (cond->Type == kNodeConstant) {
        if (cond->Value != 0.0f) {
            freeParseNode(op1);
            return op0;
        }
        freeParseNode(op0);
        return op1;
    }
    tParseNode* ex = newParseNode();
    ex->Type = kNodeSelection;
    ex->Operand1 = cond;
    ex->Operand2 = op0;
    ex->Operand3 = op1;
    return ex;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseOr__15cInputMapParser);
#ifdef SKIP_ASM
tParseNode* cInputMapParser::parseOr()
{
    tParseNode* left = parseAnd();
    if (left == 0) {
        return 0;
    }
    bool isTrue = false;
    if (left->Type == kNodeConstant && left->Value != 0.0f) {
        isTrue = true;
    }
    while (CurrentToken == kTokenOr) {
        readToken();
        tParseNode* right = parseAnd();
        if (right == 0) {
            freeParseNode(left);
            return 0;
        }
        if (isTrue) {
            left->Value = 1.0f;
            freeParseNode(right);
        } else if (right->Type == kNodeConstant) {
            if (right->Value != 0.0f) {
                right->Value = 1.0f;
                freeParseNode(left);
                left = right;
                isTrue = true;
            } else {
                freeParseNode(right);
            }
        } else if (left->Type == kNodeConstant) {
            freeParseNode(left);
            left = right;
        } else {
            tParseNode* ex = newParseNode();
            ex->Operand1 = left;
            ex->Operand2 = right;
            ex->Type = kNodeOr;
            left = ex;
        }
    }
    return left;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseAnd__15cInputMapParser);
#ifdef SKIP_ASM
tParseNode* cInputMapParser::parseAnd()
{
    tParseNode* left = parseCompare();
    if (left == 0) {
        return 0;
    }
    bool isFalse = false;
    if (left->Type == kNodeConstant && left->Value == 0.0f) {
        isFalse = true;
    }
    while (CurrentToken == kTokenAnd) {
        readToken();
        tParseNode* right = parseCompare();
        if (right == 0) {
            freeParseNode(left);
            return 0;
        }
        if (isFalse) {
            freeParseNode(right);
        } else if (right->Type == kNodeConstant) {
            if (right->Value == 0.0f) {
                freeParseNode(left);
                left = right;
                isFalse = true;
            } else {
                freeParseNode(right);
                if (left->Type == kNodeConstant) {
                    left->Value = 1.0f;
                }
            }
        } else if (left->Type == kNodeConstant) {
            freeParseNode(left);
            left = right;
        } else {
            tParseNode* ex = newParseNode();
            ex->Operand1 = left;
            ex->Operand2 = right;
            ex->Type = kNodeAnd;
            left = ex;
        }
    }
    return left;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseCompare__15cInputMapParser);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
tParseNode* cInputMapParser::parseCompare()
{
    tParseNode* left = parseSum();
    if (left == 0) {
        return 0;
    }
    for (;;) {
        eNodeType type;
        switch (CurrentToken) {
        case kTokenLS:
            type = kNodeLS;
            break;
        case kTokenLE:
            type = kNodeLE;
            break;
        case kTokenGE:
            type = kNodeGE;
            break;
        case kTokenGR:
            type = kNodeGR;
            break;
        case kTokenEQ:
            type = kNodeEQ;
            break;
        case kTokenNE:
            type = kNodeNE;
            break;
        default:
            return left;
        }
        readToken();
        tParseNode* right = parseSum();
        if (right == 0) {
            freeParseNode(left);
            return 0;
        }
        if (left->Type == kNodeConstant && right->Type == kNodeConstant) {
            switch (type) {
            case kNodeLS:
                left->Value = left->Value < right->Value ? 1.0f : 0.0f;
                break;
            case kNodeLE:
                left->Value = left->Value <= right->Value ? 1.0f : 0.0f;
                break;
            case kNodeGE:
                left->Value = left->Value >= right->Value ? 1.0f : 0.0f;
                break;
            case kNodeGR:
                left->Value = left->Value > right->Value ? 1.0f : 0.0f;
                break;
            case kNodeEQ:
                left->Value = left->Value == right->Value ? 1.0f : 0.0f;
                break;
            case kNodeNE:
                left->Value = left->Value != right->Value ? 1.0f : 0.0f;
                break;
            }
            freeParseNode(right);
        } else {
            tParseNode* ex = newParseNode();
            ex->Operand1 = left;
            ex->Type = type;
            ex->Operand2 = right;
            left = ex;
        }
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseSum__15cInputMapParser);
#ifdef SKIP_ASM
// All constants of a sum are gathered in the first one, wherever they stand.
tParseNode* cInputMapParser::parseSum()
{
    tParseNode* left = parseProduct();
    if (left == 0) {
        return 0;
    }
    tParseNode* constant = 0;
    if (left->Type == kNodeConstant) {
        constant = left;
    }
    for (;;) {
        eNodeType type;
        switch (CurrentToken) {
        case kTokenPlus:
            type = kNodeAdd;
            break;
        case kTokenMinus:
            type = kNodeSub;
            break;
        default:
            return left;
        }
        readToken();
        tParseNode* right = parseProduct();
        if (right == 0) {
            freeParseNode(left);
            return 0;
        }
        if (right->Type == kNodeConstant) {
            if (constant != 0) {
                switch (type) {
                case kNodeAdd:
                    constant->Value += right->Value;
                    break;
                case kNodeSub:
                    constant->Value -= right->Value;
                    break;
                }
                freeParseNode(right);
            } else {
                constant = right;
                if (type == kNodeSub) {
                    right->Value = -right->Value;
                }
                tParseNode* ex = newParseNode();
                ex->Operand1 = left;
                ex->Type = kNodeAdd;
                ex->Operand2 = right;
                left = ex;
            }
        } else {
            tParseNode* ex = newParseNode();
            ex->Operand1 = left;
            ex->Type = type;
            ex->Operand2 = right;
            left = ex;
        }
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseProduct__15cInputMapParser);
#ifdef SKIP_ASM
// As parseSum. "a * 2 / b * 3" is right that way, "2 / b * 3" too: only constants move.
tParseNode* cInputMapParser::parseProduct()
{
    tParseNode* left = parseTerm();
    if (left == 0) {
        return 0;
    }
    tParseNode* constant = 0;
    if (left->Type == kNodeConstant) {
        constant = left;
    }
    for (;;) {
        eNodeType type;
        switch (CurrentToken) {
        case kTokenMul:
            type = kNodeMul;
            break;
        case kTokenDiv:
            type = kNodeDiv;
            break;
        default:
            return left;
        }
        readToken();
        tParseNode* right = parseTerm();
        if (right == 0) {
            freeParseNode(left);
            return 0;
        }
        if (right->Type == kNodeConstant) {
            if (constant != 0) {
                switch (type) {
                case kNodeMul:
                    constant->Value *= right->Value;
                    break;
                case kNodeDiv:
                    constant->Value /= right->Value;
                    break;
                }
                freeParseNode(right);
            } else {
                constant = right;
                if (type == kNodeDiv) {
                    right->Value = 1.0f / right->Value;
                }
                tParseNode* ex = newParseNode();
                ex->Operand1 = left;
                ex->Type = kNodeMul;
                ex->Operand2 = right;
                left = ex;
            }
        } else {
            tParseNode* ex = newParseNode();
            ex->Operand1 = left;
            ex->Type = type;
            ex->Operand2 = right;
            left = ex;
        }
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseTerm__15cInputMapParser);
#ifdef SKIP_ASM
// A button[.modifier], a config value, a statement's name[.modifier], a number, a sign, (expression) or a function.
tParseNode* cInputMapParser::parseTerm()
{
    tParseNode* ex;
    switch (CurrentToken) {
    case kTokenIdent: {
        int button = lookupButtonName(TokenText);
        if (button >= 0) {
            eButtonModifiers modifier = kButtonModifier_Default;
            readToken();
            if (CurrentToken == kTokenPeriod) {
                readToken();
                if (CurrentToken != kTokenIdent) {
                    error(str_Expected_modifier_after_button);
                    return 0;
                }
                modifier = lookupModifierName(TokenText);
                if (modifier == kButtonModifier_Num) {
                    error(str_Illegal_modifier_on_button_pct_s, TokenText);
                    return 0;
                }
                readToken();
            }
            ex = newParseNode();
            ex->Type = kNodeButton;
            ex->Index = button;
            ex->Modifier = modifier;
            return ex;
        }
        int config = lookupConfigName(TokenText);
        if (config >= 0) {
            readToken();
            ex = newParseNode();
            ex->Type = kNodeConfig;
            ex->Index = config;
            return ex;
        }
        tIdentifier* ident = lookupIdentifierName(TokenText);
        if (ident != 0) {
            readToken();
            if (ident == CurrentIdentifier) {
                error(str_Recursive_identifier_definition);
                return 0;
            }
            eButtonModifiers modifier = kButtonModifier_Default;
            if (CurrentToken == kTokenPeriod) {
                readToken();
                if (CurrentToken != kTokenIdent) {
                    error(str_Expected_modifier_after_button);
                    return 0;
                }
                modifier = lookupModifierName(TokenText);
                if (modifier == kButtonModifier_Num) {
                    error(str_Illegal_modifier_on_reference_pct_s, TokenText);
                    return 0;
                }
                readToken();
            }
            if (ident->Expression->Type == kNodeConstant) {
                ex = newParseNode();
                ex->Type = kNodeConstant;
                ex->Value = ident->Expression->Value;
                return ex;
            }
            ex = newParseNode();
            ex->Type = kNodeReference;
            ex->Identifier = ident;
            ex->Modifier = modifier;
            return ex;
        }
        error(str_Unexpected_identifier_pct_s, TokenText);
        return 0;
    }
    case kTokenConstant: {
        ex = newParseNode();
        ex->Type = kNodeConstant;
        ex->Value = TokenValue;
        readToken();
        return ex;
    }
    case kTokenPlus:
        readToken();
        return parseTerm();
    case kTokenMinus: {
        readToken();
        tParseNode* op = parseTerm();
        if (op == 0) {
            return 0;
        }
        if (op->Type == kNodeConstant) {
            op->Value = -op->Value;
            return op;
        }
        ex = newParseNode();
        ex->Type = kNodeNeg;
        ex->Operand1 = op;
        return ex;
    }
    case kTokenNot: {
        readToken();
        tParseNode* op = parseTerm();
        if (op == 0) {
            return 0;
        }
        if (op->Type == kNodeConstant) {
            op->Value = op->Value == 0.0f ? 1.0f : 0.0f;
            return op;
        }
        ex = newParseNode();
        ex->Type = kNodeNot;
        ex->Operand1 = op;
        return ex;
    }
    case kTokenOpenBracket: {
        readToken();
        ex = parseExpression();
        if (CurrentToken != kTokenCloseBracket) {
            error(str_Expected_in_expression);
            freeParseNode(ex);
            return 0;
        }
        readToken();
        return ex;
    }
    case kTokenMax:
        readToken();
        return parseBinaryFunc(kNodeMax);
    case kTokenMin:
        readToken();
        return parseBinaryFunc(kNodeMin);
    case kTokenPow:
        readToken();
        return parseBinaryFunc(kNodePow);
    case kTokenAtan2:
        readToken();
        return parseBinaryFunc(kNodeAtan2);
    case kTokenAtan:
        readToken();
        return parseUnaryFunc(kNodeAtan);
    case kTokenSin:
        readToken();
        return parseUnaryFunc(kNodeSin);
    case kTokenCos:
        readToken();
        return parseUnaryFunc(kNodeCos);
    case kTokenExp:
        readToken();
        return parseUnaryFunc(kNodeExp);
    case kTokenLog:
        readToken();
        return parseUnaryFunc(kNodeLog);
    case kTokenFloor:
        readToken();
        return parseUnaryFunc(kNodeFloor);
    case kTokenCeil:
        readToken();
        return parseUnaryFunc(kNodeCeil);
    case kTokenAbs:
        readToken();
        return parseUnaryFunc(kNodeAbs);
    case kTokenSqrt:
        readToken();
        return parseUnaryFunc(kNodeSqrt);
    case kTokenMinRadian:
        readToken();
        return parseUnaryFunc(kNodeMinRadian);
    default:
        error(str_Expected_term_in_expression);
        return 0;
    }
}
#endif
// x to the power y; a negative x gives no number.
static inline float PowF(float x, float y)
{
    return expf(logf(x) * y);
}

//100%
INCLUDE_ASM("input/inputparse", parseBinaryFunc__15cInputMapParser9eNodeType);
#ifdef SKIP_ASM
// The "(a, b)" of max, min, pow and atan2.
tParseNode* cInputMapParser::parseBinaryFunc(eNodeType type)
{
    if (CurrentToken != kTokenOpenBracket) {
        error(str_Expected_in_expression_b);
        return 0;
    }
    readToken();
    tParseNode* op0 = parseExpression();
    if (op0 == 0) {
        return 0;
    }
    if (CurrentToken != kTokenComma) {
        error(str_Expected_in_expression_c);
        freeParseNode(op0);
        return 0;
    }
    readToken();
    tParseNode* op1 = parseExpression();
    if (op1 == 0) {
        return 0; // op0 is not given back
    }
    if (CurrentToken != kTokenCloseBracket) {
        error(str_Expected_in_expression);
        freeParseNode(op0);
        freeParseNode(op1);
        return 0;
    }
    readToken();
    if (op0->Type == kNodeConstant && op1->Type == kNodeConstant) {
        switch (type) {
        case kNodeMin:
            op0->Value = MinOf(op1->Value, op0->Value);
            break;
        case kNodeMax:
            op0->Value = MaxOf(op1->Value, op0->Value);
            break;
        case kNodePow:
            op0->Value = PowF(op0->Value, op1->Value);
            break;
        case kNodeAtan2:
            op0->Value = ATan2F(op0->Value, op1->Value);
            break;
        }
        freeParseNode(op1);
        return op0;
    }
    tParseNode* ex = newParseNode();
    ex->Type = type;
    ex->Operand1 = op0;
    ex->Operand2 = op1;
    return ex;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", parseUnaryFunc__15cInputMapParser9eNodeType);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The "(a)" of the other functions.
tParseNode* cInputMapParser::parseUnaryFunc(eNodeType type)
{
    if (CurrentToken != kTokenOpenBracket) {
        error(str_Expected_in_expression_b);
        return 0;
    }
    readToken();
    tParseNode* op = parseExpression();
    if (op == 0) {
        return 0;
    }
    if (CurrentToken != kTokenCloseBracket) {
        error(str_Expected_in_expression);
        freeParseNode(op);
        return 0;
    }
    readToken();
    if (op->Type == kNodeConstant) {
        switch (type) {
        case kNodeAtan:
            op->Value = ATanF(op->Value);
            break;
        case kNodeSin:
            op->Value = fSin(op->Value);
            break;
        case kNodeCos:
            op->Value = fCos(op->Value);
            break;
        case kNodeExp:
            op->Value = expf(op->Value);
            break;
        case kNodeLog:
            op->Value = logf(op->Value);
            break;
        case kNodeFloor:
            op->Value = FloorF(op->Value);
            break;
        case kNodeCeil:
            op->Value = CeilF(op->Value);
            break;
        case kNodeAbs:
            op->Value = AbsF(op->Value);
            break;
        case kNodeSqrt:
            op->Value = SqrtF(op->Value);
            break;
        case kNodeMinRadian:
            op->Value = minradian(op->Value);
            break;
        }
        return op;
    }
    tParseNode* ex = newParseNode();
    ex->Type = type;
    ex->Operand1 = op;
    return ex;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", compileStatement__15cInputMapParserPCcP12tInputOpCodei16eButtonModifiers);
#ifdef SKIP_ASM
// Turns a statement into the program cInputExec runs; its result ends up in register 0. Returns the program's length,
// -1 when there is no such statement or no room.
int cInputMapParser::compileStatement(const char* id, tInputOpCode* codes, int clen, eButtonModifiers defaultModifier)
{
    tIdentifier* ident = lookupIdentifierName(id);
    if (ident == 0) {
        error(str_unknown_identifier_pct_s, id);
        return -1;
    }
    int reg = 0;
    int len = compileParseNode(ident->Expression, reg, codes, clen, defaultModifier);
    clen -= len;
    codes += len;
    if (clen <= 0) {
        error(str_opcode_buffer_overflow);
        return -1;
    }
    codes->Base.opcode = kInputOpCodeEnd;
    codes->Base.pad = 0;
    return len + 1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", compileParseNode__15cInputMapParserP10tParseNodeRiP12tInputOpCodei16eButtonModifiers);
#ifdef SKIP_ASM
// Writes the code that leaves a node's value in reg, and returns its length (-1: a mistake). With reg negative the node
// says where its value is: a button or a config value has a register already, for the rest a free one is taken.
int cInputMapParser::compileParseNode(tParseNode* node, int& reg, tInputOpCode* codes, int clen,
                                      eButtonModifiers defaultModifier)
{
    switch (node->Type) {
    case kNodeConstant:
        getOutputRegister(reg);
        if (reg < 0) {
            error(str_failed_to_allocate_temporary_register);
            return -1;
        }
        if (clen < 2) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        codes->Binary.opcode = kInputOpCodeLoad;
        codes->Binary.dest = reg;
        codes->Binary.operand1 = 0;
        codes->Binary.operand2 = 0;
        codes[1].Float.value = node->Value;
        return 2;
    case kNodeReference:
        return compileParseNode(node->Identifier->Expression, reg, codes, clen,
                                node->Modifier != kButtonModifier_Default ? node->Modifier : defaultModifier);
    case kNodeButton: {
        int buttonreg = buttonToRegister(node->Index, node->Modifier == kButtonModifier_Default ? defaultModifier
                                                                                                : node->Modifier);
        if (reg == kNoRegister) {
            reg = buttonreg;
            return 0;
        }
        if (clen <= 0) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        codes->Binary.opcode = kInputOpCodeMove;
        codes->Binary.dest = reg;
        codes->Binary.operand1 = buttonreg;
        codes->Binary.operand2 = 0;
        return 1;
    }
    case kNodeConfig:
        if (reg == kNoRegister) {
            reg = configToRegister(node->Index);
            return 0;
        }
        if (clen <= 0) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        codes->Binary.opcode = kInputOpCodeMove;
        codes->Binary.dest = reg;
        codes->Binary.operand1 = configToRegister(node->Index);
        codes->Binary.operand2 = 0;
        return 1;
    case kNodeSelection: {
        // condition; BranchFalse to B; A; Branch to the end; B
        int treg = kNoRegister;
        int len0 = compileParseNode(node->Operand1, treg, codes, clen, defaultModifier);
        if (len0 < 0) {
            return -1;
        }
        codes += len0;
        clen -= len0;
        if (clen <= 0) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        codes->Branch.opcode = kInputOpCodeBranchFalse;
        codes->Branch.operand = treg;
        freeOutputRegister(treg);
        clen--;
        int len1 = compileParseNode(node->Operand2, reg, codes + 1, clen, defaultModifier);
        if (len1 < 0) {
            return -1;
        }
        if (len1 + 1 > kMaxBranchOffset) {
            error(str_branch_offset_overflow);
            return -1;
        }
        codes->Branch.offset = len1 + 1;
        codes += len1 + 1;
        clen -= len1;
        if (clen <= 0) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        codes->Branch.opcode = kInputOpCodeBranch;
        codes->Branch.operand = 0;
        int len2 = compileParseNode(node->Operand3, reg, codes + 1, clen - 1, defaultModifier);
        if (len2 < 0) {
            return -1;
        }
        if (len2 > kMaxBranchOffset) {
            error(str_branch_offset_overflow);
            return -1;
        }
        codes->Branch.offset = len2;
        return len0 + len1 + len2 + 2;
    }
    case kNodeOr:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeOr, defaultModifier);
    case kNodeAnd:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeAnd, defaultModifier);
    case kNodeGR:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeGR, defaultModifier);
    case kNodeGE:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeGE, defaultModifier);
    case kNodeLS:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeLS, defaultModifier);
    case kNodeLE:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeLE, defaultModifier);
    case kNodeEQ:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeEQ, defaultModifier);
    case kNodeNE:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeNE, defaultModifier);
    case kNodeAdd:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeAdd, defaultModifier);
    case kNodeSub:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeSub, defaultModifier);
    case kNodeMul:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeMul, defaultModifier);
    case kNodeDiv:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeDiv, defaultModifier);
    case kNodeMax:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeMax, defaultModifier);
    case kNodeMin:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeMin, defaultModifier);
    case kNodePow:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodePow, defaultModifier);
    case kNodeAtan2:
        return compileBinaryNode(node, reg, codes, clen, kInputOpCodeAtan2, defaultModifier);
    case kNodeAtan:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeAtan, defaultModifier);
    case kNodeSin:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeSin, defaultModifier);
    case kNodeCos:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeCos, defaultModifier);
    case kNodeExp:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeExp, defaultModifier);
    case kNodeLog:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeLog, defaultModifier);
    case kNodeFloor:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeFloor, defaultModifier);
    case kNodeCeil:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeCeil, defaultModifier);
    case kNodeAbs:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeAbs, defaultModifier);
    case kNodeSqrt:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeSqrt, defaultModifier);
    case kNodeMinRadian:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeMinRadian, defaultModifier);
    case kNodeNeg:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeNeg, defaultModifier);
    case kNodeNot:
        return compileUnaryNode(node, reg, codes, clen, kInputOpCodeNot, defaultModifier);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", compileBinaryNode__15cInputMapParserP10tParseNodeRiP12tInputOpCodei13eInputOpCodes16eButtonModifiers);
#ifdef SKIP_ASM
int cInputMapParser::compileBinaryNode(tParseNode* node, int& reg, tInputOpCode* codes, int clen, eInputOpCodes opcode,
                                       eButtonModifiers defaultModifier)
{
    int reg0 = kNoRegister;
    int len0 = compileParseNode(node->Operand1, reg0, codes, clen, defaultModifier);
    if (len0 < 0) {
        return -1;
    }
    codes += len0;
    clen -= len0;
    int reg1 = kNoRegister;
    int len1 = compileParseNode(node->Operand2, reg1, codes, clen, defaultModifier);
    if (len1 < 0) {
        return -1;
    }
    codes += len1;
    clen -= len1;
    freeOutputRegister(reg1);
    freeOutputRegister(reg0);
    getOutputRegister(reg);
    if (reg < 0) {
        error(str_failed_to_allocate_temporary_register);
        return -1;
    }
    if (clen <= 0) {
        error(str_opcode_buffer_overflow);
        return -1;
    }
    codes->Binary.opcode = opcode;
    codes->Binary.dest = reg;
    codes->Binary.operand1 = reg0;
    codes->Binary.operand2 = reg1;
    return len0 + len1 + 1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", compileUnaryNode__15cInputMapParserP10tParseNodeRiP12tInputOpCodei13eInputOpCodes16eButtonModifiers);
#ifdef SKIP_ASM
int cInputMapParser::compileUnaryNode(tParseNode* node, int& reg, tInputOpCode* codes, int clen, eInputOpCodes opcode,
                                      eButtonModifiers defaultModifier)
{
    int reg0 = kNoRegister;
    int len0 = compileParseNode(node->Operand1, reg0, codes, clen, defaultModifier);
    if (len0 < 0) {
        return -1;
    }
    codes += len0;
    clen -= len0;
    freeOutputRegister(reg0);
    getOutputRegister(reg);
    if (reg < 0) {
        error(str_failed_to_allocate_temporary_register);
        return -1;
    }
    if (clen <= 0) {
        error(str_opcode_buffer_overflow);
        return -1;
    }
    codes->Binary.opcode = opcode;
    codes->Binary.dest = reg;
    codes->Binary.operand1 = reg0;
    codes->Binary.operand2 = 0;
    return len0 + 1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", __10cInputExec);
#ifdef SKIP_ASM
cInputExec::cInputExec()
{
    DefaultButtonModifier = kButtonModifier_Value;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", getRegister__10cInputExeci);
#ifdef SKIP_ASM
// A register's value: a temporary, a config value or a button's state.
float cInputExec::getRegister(int reg)
{
    if (reg >= 0 && reg < kNumTempRegisters) {
        return Temp[reg];
    }
    if (reg >= kFirstConfigRegister && reg < kFirstConfigRegister + kNumConfigRegisters) {
        return getConfig(reg - kFirstConfigRegister);
    }
    if (reg >= kFirstButtonRegister && reg < kFirstButtonRegister + kNumInputButtons * kButtonModifier_Num) {
        reg -= kFirstButtonRegister;
        return getButton(reg / kButtonModifier_Num, (eButtonModifiers)(reg % kButtonModifier_Num));
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", getTempReg__10cInputExeci);
#ifdef SKIP_ASM
float& cInputExec::getTempReg(int reg)
{
    return Temp[reg];
}
#endif

//100%
INCLUDE_ASM("input/inputparse", getButton__10cInputExeci16eButtonModifiers);
#ifdef SKIP_ASM
float cInputExec::getButton(int button, eButtonModifiers modifier)
{
    switch (modifier) {
    case kButtonModifier_Value:
        return Pad->getButtonValue(button);
    case kButtonModifier_Held:
        return Pad->isButtonHeld(button);
    case kButtonModifier_Pressed:
        return Pad->isButtonPressed(button);
    case kButtonModifier_Released:
        return Pad->isButtonReleased(button);
    case kButtonModifier_Repeat:
        return Pad->isButtonRepeated(button);
    case kButtonModifier_Default:
        return getButton(button, DefaultButtonModifier);
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", getConfig__10cInputExeci);
#ifdef SKIP_ASM
// The pad's type (0) is always 0: nothing sets it.
float cInputExec::getConfig(int config)
{
    if (config == kConfig_PadType) {
        return 0.0f;
    }
    return Config[config];
}
#endif

//100%
INCLUDE_ASM("input/inputparse", execute__10cInputExecP9cInputPadP12tInputOpCode);
#ifdef SKIP_ASM
// Runs a compiled statement (cInputMapParser::compileStatement) on a pad's state and returns its result.
float cInputExec::execute(cInputPad* pad, tInputOpCode* code)
{
    int pc = 0;
    bool done = false;
    Pad = pad;
    do {
        const tInputOpCode* op = &code[pc++];
        switch (op->Base.opcode) {
        case kInputOpCodeLoad:
            getTempReg(op->Load.dest) = code[pc++].Float.value;
            break;
        case kInputOpCodeMove:
            getTempReg(op->Unary.dest) = getRegister(op->Unary.operand);
            break;
        case kInputOpCodeBranchFalse:
            if (getRegister(op->Branch.operand) == 0.0f) {
                pc += op->Branch.offset;
            }
            break;
        case kInputOpCodeBranch:
            pc += op->Branch.offset;
            break;
        case kInputOpCodeOr:
            getTempReg(op->Binary.dest) =
                getRegister(op->Binary.operand1) != 0.0f || getRegister(op->Binary.operand2) != 0.0f;
            break;
        case kInputOpCodeAnd:
            getTempReg(op->Binary.dest) =
                getRegister(op->Binary.operand1) != 0.0f && getRegister(op->Binary.operand2) != 0.0f;
            break;
        case kInputOpCodeGR:
            getTempReg(op->Binary.dest) =
                getRegister(op->Binary.operand1) > getRegister(op->Binary.operand2) ? 1.0f : 0.0f;
            break;
        case kInputOpCodeGE:
            getTempReg(op->Binary.dest) =
                getRegister(op->Binary.operand1) >= getRegister(op->Binary.operand2) ? 1.0f : 0.0f;
            break;
        case kInputOpCodeLS:
            getTempReg(op->Binary.dest) =
                getRegister(op->Binary.operand1) < getRegister(op->Binary.operand2) ? 1.0f : 0.0f;
            break;
        case kInputOpCodeLE:
            getTempReg(op->Binary.dest) =
                getRegister(op->Binary.operand1) <= getRegister(op->Binary.operand2) ? 1.0f : 0.0f;
            break;
        case kInputOpCodeEQ:
            getTempReg(op->Binary.dest) =
                getRegister(op->Binary.operand1) == getRegister(op->Binary.operand2) ? 1.0f : 0.0f;
            break;
        case kInputOpCodeNE:
            getTempReg(op->Binary.dest) =
                getRegister(op->Binary.operand1) != getRegister(op->Binary.operand2) ? 1.0f : 0.0f;
            break;
        case kInputOpCodeAdd:
            getTempReg(op->Binary.dest) = getRegister(op->Binary.operand1) + getRegister(op->Binary.operand2);
            break;
        case kInputOpCodeSub:
            getTempReg(op->Binary.dest) = getRegister(op->Binary.operand1) - getRegister(op->Binary.operand2);
            break;
        case kInputOpCodeMul:
            getTempReg(op->Binary.dest) = getRegister(op->Binary.operand1) * getRegister(op->Binary.operand2);
            break;
        case kInputOpCodeDiv:
            getTempReg(op->Binary.dest) = getRegister(op->Binary.operand1) / getRegister(op->Binary.operand2);
            break;
        case kInputOpCodeMax:
            getTempReg(op->Binary.dest) = getRegister(op->Binary.operand1) > getRegister(op->Binary.operand2)
                ? getRegister(op->Binary.operand1)
                : getRegister(op->Binary.operand2);
            break;
        case kInputOpCodeMin:
            getTempReg(op->Binary.dest) = getRegister(op->Binary.operand1) < getRegister(op->Binary.operand2)
                ? getRegister(op->Binary.operand1)
                : getRegister(op->Binary.operand2);
            break;
        case kInputOpCodePow:
            getTempReg(op->Binary.dest) =
                PowF(getRegister(op->Binary.operand1), getRegister(op->Binary.operand2));
            break;
        case kInputOpCodeAtan2:
            getTempReg(op->Binary.dest) =
                ATan2F(getRegister(op->Binary.operand1), getRegister(op->Binary.operand2));
            break;
        case kInputOpCodeAtan:
            getTempReg(op->Unary.dest) = ATanF(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeSin:
            getTempReg(op->Unary.dest) = fSin(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeCos:
            getTempReg(op->Unary.dest) = fCos(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeExp:
            getTempReg(op->Unary.dest) = expf(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeLog:
            getTempReg(op->Unary.dest) = logf(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeFloor:
            getTempReg(op->Unary.dest) = FloorF(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeCeil:
            getTempReg(op->Unary.dest) = CeilF(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeAbs:
            getTempReg(op->Unary.dest) = AbsF(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeSqrt:
            getTempReg(op->Unary.dest) = SqrtF(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeMinRadian:
            getTempReg(op->Unary.dest) = minradian(getRegister(op->Unary.operand));
            break;
        case kInputOpCodeNeg:
            getTempReg(op->Unary.dest) = -getRegister(op->Unary.operand);
            break;
        case kInputOpCodeNot:
            getTempReg(op->Unary.dest) = getRegister(op->Unary.operand) == 0.0f ? 1.0f : 0.0f;
            break;
        case kInputOpCodeEnd:
            done = true;
            break;
        }
    } while (!done);
    return getRegister(0);
}
#endif

//100%
INCLUDE_ASM("input/inputparse", loadFileSize__18cInputPreProcessorPCcPi);
#ifdef SKIP_ASM
// Reads a file with its "#include"s into a new block of memory.
char* cInputPreProcessor::loadFileSize(const char* fn, int* size)
{
    char path[128];
    char fileName[32];
    OutputTop = 0;
    OutputLen = 2048;
    OutputBuf = new ("PreProcBuf", 0, 0) char[2048];
    const char* s = strrchr(fn, '/');
    if (s != 0) {
        s++;
        const unsigned int pathlen = s - fn;
        strncpy(path, fn, pathlen);
        path[pathlen] = 0;
        strcpy(fileName, s);
    } else {
        path[0] = 0;
        strcpy(fileName, fn);
    }
    readFile(path, fileName);
    char* ret = new (fn, 0x100, 0) char[OutputTop];
    memcopy(ret, OutputBuf, OutputTop);
    if (OutputBuf != 0) {
        cMemMan_free(OutputBuf);
    }
    *size = OutputTop;
    return ret;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", readFile__18cInputPreProcessorPCcT1);
#ifdef SKIP_ASM
void cInputPreProcessor::readFile(const char* path, const char* fn)
{
    char name[160];
    tInputSource isrc;
    sprintf(name, "%s%s", path, fn);
    isrc.ReadPtr = isrc.Data = (const unsigned char*)FILE_loadsize(name, &isrc.DataLen, 0);
    isrc.LineNumber = 1;
    readChar(isrc);
    writeTagLine(isrc.LineNumber, name);
    while (copyLine(isrc, path, fn)) {
    }
    if (isrc.Data != 0) {
        cMemMan_free((void*)isrc.Data);
    }
}
#endif
// The preprocessor's own, without the line's end.
static inline bool isBlank(int c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

static inline bool isLetter(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

//100%
INCLUDE_ASM("input/inputparse", copyLine__18cInputPreProcessorR12tInputSourcePCcT2);
#ifdef SKIP_ASM
// Copies a line; a comment counts only at its start. Returns false at the end of the file.
bool cInputPreProcessor::copyLine(tInputSource& isrc, const char* path, const char* fn)
{
    while (isBlank(CurrentChar)) {
        writeChar(CurrentChar);
        readChar(isrc);
        if (CurrentChar < 0) {
            return false;
        }
    }
    if (CurrentChar == '#') {
        readChar(isrc);
        readCmdLine(isrc, path, fn);
        return CurrentChar >= 0;
    }
    if (CurrentChar == '/') {
        readChar(isrc);
        if (CurrentChar == '/') {
            skipCppComment(isrc, path, fn);
            return CurrentChar >= 0;
        }
        if (CurrentChar == '*') {
            readChar(isrc);
            skipCComment(isrc, path, fn);
            return CurrentChar >= 0;
        }
        writeChar('/');
    }
    while (CurrentChar >= 0) {
        writeChar(CurrentChar);
        if (CurrentChar == '\n') {
            isrc.LineNumber++;
            readChar(isrc);
            break;
        }
        readChar(isrc);
    }
    return CurrentChar >= 0;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", writeString__18cInputPreProcessorPCc);
#ifdef SKIP_ASM
void cInputPreProcessor::writeString(const char* str)
{
    while (*str != 0) {
        writeChar(*str++);
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", writeChar__18cInputPreProcessorc);
#ifdef SKIP_ASM
void cInputPreProcessor::writeChar(char c)
{
    if (OutputTop == OutputLen) {
        int newlen = MaxOf(OutputTop + 1024, OutputTop * 3 / 2);
        char* buf = new ("PreProcBuf", 0, 0) char[newlen];
        memcopy(buf, OutputBuf, OutputLen);
        if (OutputBuf != 0) {
            cMemMan_free(OutputBuf);
        }
        OutputBuf = buf;
        OutputLen = newlen;
    }
    OutputBuf[OutputTop++] = c;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", writeTagLine__18cInputPreProcessoriPCc);
#ifdef SKIP_ASM
// Tells cInputMapParser::readToken which file and line the text after it comes from.
void cInputPreProcessor::writeTagLine(int line, const char* fn)
{
    char buf[176];
    sprintf(buf, "# %d \"%s\"\n", line, fn);
    writeString(buf);
}
#endif

//100%
INCLUDE_ASM("input/inputparse", readChar__18cInputPreProcessorR12tInputSource);
#ifdef SKIP_ASM
void cInputPreProcessor::readChar(tInputSource& isrc)
{
    if (isrc.ReadPtr == isrc.Data + isrc.DataLen) {
        CurrentChar = -1;
    } else {
        CurrentChar = *isrc.ReadPtr++;
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", skipCComment__18cInputPreProcessorR12tInputSourcePCcT2);
#ifdef SKIP_ASM
// Line breaks in the comment stay, so that the line numbers are right; one without any becomes a blank.
void cInputPreProcessor::skipCComment(tInputSource& isrc, const char* path, const char* fn)
{
    bool oneLine = true;
    for (;;) {
        if (CurrentChar == '\n') {
            isrc.LineNumber++;
            writeChar(CurrentChar);
            oneLine = false;
            readChar(isrc);
        } else if (CurrentChar == '*') {
            readChar(isrc);
            if (CurrentChar == '/') {
                readChar(isrc);
                if (oneLine) {
                    writeChar(' ');
                }
                return;
            }
        } else if (CurrentChar < 0) {
            error(isrc, path, fn, str_unexpected_EOF_in_comment);
            return;
        } else {
            readChar(isrc);
        }
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", skipCppComment__18cInputPreProcessorR12tInputSourcePCcT2);
#ifdef SKIP_ASM
void cInputPreProcessor::skipCppComment(tInputSource& isrc, const char* path, const char* fn)
{
    while (true) {
        if (CurrentChar == '\n') {
            isrc.LineNumber++;
            writeChar(CurrentChar);
            readChar(isrc);
            return;
        } else if (CurrentChar < 0) {
            error(isrc, path, fn, str_unexpected_EOF_in_comment);
            return;
        } else {
            readChar(isrc);
        }
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", skipToEOL__18cInputPreProcessorR12tInputSource);
#ifdef SKIP_ASM
void cInputPreProcessor::skipToEOL(tInputSource& isrc)
{
    while (CurrentChar >= 0) {
        readChar(isrc);
        if (CurrentChar == '\n') {
            readChar(isrc);
            isrc.LineNumber++;
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", readCmdLine__18cInputPreProcessorR12tInputSourcePCcT2);
#ifdef SKIP_ASM
// A "#" line. Only #include "FILE" is known; the file is looked for beside this one.
void cInputPreProcessor::readCmdLine(tInputSource& isrc, const char* path, const char* fn)
{
    while (isBlank(CurrentChar)) {
        readChar(isrc);
    }
    if (CurrentChar <= 0) {
        error(isrc, path, fn, "unexpected EOF in pre-processor command");
        return;
    }
    char buf[16];
    char* p = buf;
    do {
        if (!isLetter(CurrentChar)) {
            break;
        }
        *p++ = CurrentChar;
        readChar(isrc);
    } while (p - buf < (int)sizeof(buf) - 1);
    *p = 0;
    if (strcmp(buf, "include") == 0) {
        char filename[160];
        while (isBlank(CurrentChar)) {
            readChar(isrc);
        }
        if (CurrentChar != '"') {
            error(isrc, path, fn, "illegal 'include' directive");
            skipToEOL(isrc);
            return;
        }
        readChar(isrc);
        int i = 0;
        while (CurrentChar != '"') {
            if (CurrentChar < 0 || CurrentChar == '\n') {
                error(isrc, path, fn, "illegal 'include' directive");
                skipToEOL(isrc);
                return;
            }
            filename[i++] = CurrentChar;
            readChar(isrc);
        }
        filename[i] = 0;
        readChar(isrc);
        while (isBlank(CurrentChar)) {
            readChar(isrc);
        }
        if (CurrentChar >= 0 && CurrentChar != '\n') {
            error(isrc, path, fn, "illegal 'include' directive");
            skipToEOL(isrc);
            return;
        }
        if (CurrentChar == '\n') {
            isrc.LineNumber++;
        }
        readFile(path, filename);
        char name[160];
        sprintf(name, "%s%s", path, fn);
        writeTagLine(isrc.LineNumber, name);
        readChar(isrc);
    } else {
        error(isrc, path, fn, "illegal pre-processor directive");
        skipToEOL(isrc);
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", error__18cInputPreProcessorR12tInputSourcePCcN22);
#ifdef SKIP_ASM
// Retail prints nothing.
void cInputPreProcessor::error(tInputSource&, const char*, const char*, const char*)
{
}
#endif
