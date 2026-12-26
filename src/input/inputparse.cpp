#include "common.h"
#include "eevarargs.h"
#include "input/inputpad.h"
#include "input/inputmap.h"
#include "input/inputparse.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "libc.h"
#include "minmax.h"
#include "eefpu.h"
#include "input/ps2pad.h"
#include "bx/cubicspline.h"
#include "bx/ps2main.h"
#include "fe/ovstate.h"

#ifdef SKIP_ASM
extern "C" void* __15cInputMapParserPCci(cInputMapParser* self, void* a1, void* a2);
#endif

//100%
INCLUDE_ASM("input/inputparse", __15cInputMapParserPCci);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Constructs an input-map parser over a script in memory and parses the whole file.
 *
 * Sets the read cursor to the start, LineNumber and IsLineStart to 1, clears the file name, the error flag
 * and the identifier count, pushes registers 63..1 onto FreeRegisters, links all 2048 parse nodes into the
 * free list and then calls cInputMapParser::parseFile().
 *
 * @param file    the script text (On Tour const char*)
 * @param length  the text's length in bytes
 */
// Initialises a compiled input map: id stack 63..1 and the node free list.
cInputMapParser::cInputMapParser(void* file, void* length)
{
    cInputMapParser* self = this;
    (*(void**)&self->FileLength) = length;
    (*(void**)&self->File) = file;
    (*(void**)&self->FilePointer) = file;
    self->NumIdentifiers = 0;
    self->LineNumber = 1;
    self->IsLineStart = 1;
    self->FileName[0] = 0;
    self->ErrorFlag = 0;
    self->NumFreeRegisters = 0;
    for (int i = 63; i > 0; i--) {
        self->FreeRegisters[self->NumFreeRegisters++] = i;
    }
    self->FreeParseNodes = &self->ParseNodes[0];
    for (int j = 1; j < 0x800; j++) {
        self->ParseNodes[j - 1].Operand1 = &self->ParseNodes[j]; // the free-list link
    }
    self->ParseNodes[0x7FF].Operand1 = 0;
    self->parseFile();
}
#endif

//100%
INCLUDE_ASM("input/inputparse", error__15cInputMapParserPCce);
#ifdef SKIP_ASM
/**
 * Reports a syntax error in the input-map script and sets the parser's error flag.
 *
 * Formats "FileName(LineNumber): " followed by the printf-style message into a 1 KB local buffer. Nothing
 * prints the buffer in this build, so only ErrorFlag = 1 has an effect.
 *
 * @param fmt  printf-style message, followed by its arguments
 */
void cInputMapParser::error(const char* fmt, ...)
{
    char buf[0x400];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf + sprintf(buf, "%s(%d): ", (char*)&FileName, LineNumber), fmt, ap);
    va_end(ap);
    ErrorFlag = 1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", skipPastSemicolon__15cInputMapParser);
#ifdef SKIP_ASM
/**
 * Skips the rest of a malformed input-map statement, up to and including its semicolon.
 *
 * Reads tokens until the current token is a semicolon (kTokenSemicolon) or end of file (kTokenEOF), then reads one
 * more. cInputMapParser::parseStatement() calls it after each error it reports.
 */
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
/**
 * Takes a parse node from the input map parser's free node list and returns it cleared.
 *
 * Pops the head of FreeParseNodes (+0xE0, linked through each node's Operand1) and zeroes the node's 16 bytes
 * (memset). There is no check for an empty list: once the 0x800-node pool is used up it reads through the list's
 * null end. The parse functions (parseOr, parseAnd, parseTerm and the others) call it for every node they build.
 *
 * @return the new node
 */
void* cInputMapParser::newParseNode()
{
    tParseNode* freeNode = FreeParseNodes;
    FreeParseNodes = (tParseNode*)(freeNode->Operand1);
    memset(freeNode, 0, 0x10);
    return freeNode;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", freeParseNode__15cInputMapParserP10tParseNode);
#ifdef SKIP_ASM
/**
 * Returns a parse node and all of its child nodes to the parser's free node list.
 *
 * The node type decides how many children are freed first: one for the unary nodes (kNodeNeg, kNodeNot, kNodeAtan
 * to kNodeMinRadian), two for the binary operators kNodeOr to kNodeDiv and kNodeMax / kNodeMin, three for
 * kNodeSelection, none for the leaves (kNodeNull to kNodeConstant) and, a leak, for kNodePow and kNodeAtan2. The
 * node is then pushed onto FreeParseNodes, linked through its first child field. A null node is ignored.
 *
 * @param node  the node to free, or 0
 */
// Frees an expression node and its children back onto the map's node free list.
void cInputMapParser::freeParseNode(tParseNode* node)
{
    if (node == 0) {
        return;
    }
    switch (node->Type) {
    case kNodeNeg: case kNodeNot:
    case kNodeAtan: case kNodeSin: case kNodeCos: case kNodeExp: case kNodeLog:
    case kNodeFloor: case kNodeCeil: case kNodeAbs: case kNodeSqrt: case kNodeMinRadian:
        freeParseNode(node->Operand1);
        break;
    case kNodeOr: case kNodeAnd: case kNodeGR: case kNodeGE: case kNodeLS: case kNodeLE:
    case kNodeEQ: case kNodeNE: case kNodeAdd: case kNodeSub: case kNodeMul: case kNodeDiv:
    case kNodeMax: case kNodeMin:
        freeParseNode(node->Operand1);
        freeParseNode(node->Operand2);
        break;
    case kNodeSelection:
        freeParseNode(node->Operand1);
        freeParseNode(node->Operand2);
        freeParseNode(node->Operand3);
        break;
    case kNodeNull: case kNodeReference: case kNodeButton: case kNodeConfig: case kNodeConstant:
    case kNodePow: case kNodeAtan2:
        break;
    }
    node->Operand1 = FreeParseNodes;
    FreeParseNodes = (tParseNode*)node;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", lookupButtonName__15cInputMapParserPCc);
#ifdef SKIP_ASM
/**
 * Parses a button name of the form "buttonN" and returns its number.
 *
 * "button" must be followed by at least one decimal digit; the name is rejected when the digits are followed
 * by a letter or '_', or when the number is 924 or more.
 *
 * @param name  identifier text from the map script
 * @return the button number, or -1 if the name is not a button name
 */
int cInputMapParser::lookupButtonName(char* name)
{
    if (strncasecmp(name, "button", 6) != 0) {
        return -1;
    }
    int firstDigit = name[6] - '0';
    if ((unsigned char)firstDigit >= 10) {
        return -1;
    }
    int n = firstDigit;
    char* cursor = name + 7;
    while ((unsigned)(*cursor - '0') < 10) {
        n = n * 10 + (*cursor++ - '0');
    }
    int alpha = 0;
    if ((unsigned)(*cursor - 'a') < 26 || (unsigned)(*cursor - 'A') < 26) {
        alpha = 1;
    }
    if (alpha) {
        return -1;
    }
    if (*cursor != '_' && n < 924) {
        return n;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", lookupModifierName__15cInputMapParserPCc);
#ifdef SKIP_ASM
/**
 * Maps a button modifier name to its modifier code.
 *
 * Compared case-insensitively (strcasecmp): "value" 0, "held" 1, "pressed" 2, "released" 3, "repeat" 4. Any
 * other name gives 6 rather than an error value.
 *
 * @param name  modifier name
 * @return the modifier code, or 6 for an unknown name
 */
int cInputMapParser::lookupModifierName(const char* name)
{
    if (strcasecmp(name, "value") == 0) {
        return 0;
    }
    if (strcasecmp(name, "held") == 0) {
        return 1;
    }
    if (strcasecmp(name, "pressed") == 0) {
        return 2;
    }
    if (strcasecmp(name, "released") == 0) {
        return 3;
    }
    int cmpResult = strcasecmp(name, "repeat");
    int modifier = 4;
    if (cmpResult != 0) {
        modifier = 6;
    }
    return modifier;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", lookupConfigName__15cInputMapParserPCc);
#ifdef SKIP_ASM
/**
 * Maps a config variable name ("padtype", "argN" or "configN") to its config index.
 *
 * "padtype" (case-insensitive) is 0; "arg" followed by a decimal N below 8 is N + 1; "config" followed by a
 * decimal N below 23 is N + 9. The number must not be followed by a letter or '_'. The prefixes are compared
 * with strncasecmp over 3 and 6 characters.
 *
 * @param name  identifier text to look up
 * @return the config index (0 to 31), or -1 if @p name is not a config name
 */
int cInputMapParser::lookupConfigName(char* name)
{
    if (strcasecmp(name, "padtype") == 0)
        return 0;
    if (strncasecmp(name, "arg", 3) == 0) {
        int digit = name[3] - '0';
        if ((unsigned char)digit < 10) {
            int n = digit;
            char* cursor = name + 4;
            while ((unsigned)(*cursor - '0') < 10) {
                n = n * 10 + (*cursor++ - '0');
            }
            int alpha = 0;
            if ((unsigned)(*cursor - 'a') < 26 || (unsigned)(*cursor - 'A') < 26) {
                alpha = 1;
            }
            if (!alpha) {
                if (*cursor != '_' && n < 8) {
                    return n + 1;
                }
            }
        }
    }
    if (strncasecmp(name, "config", 6) != 0) {
        return -1;
    }
    int digit = name[6] - '0';
    if ((unsigned char)digit >= 10) {
        return -1;
    }
    int n = digit;
    char* cursor = name + 7;
    while ((unsigned)(*cursor - '0') < 10) {
        n = n * 10 + (*cursor++ - '0');
    }
    int alpha = 0;
    if ((unsigned)(*cursor - 'a') < 26 || (unsigned)(*cursor - 'A') < 26) {
        alpha = 1;
    }
    if (alpha) {
        return -1;
    }
    if (*cursor != '_' && n < 23) {
        return n + 9;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", lookupIdentifierName__15cInputMapParserPCc);
#ifdef SKIP_ASM
/**
 * Finds an identifier already defined by the input-map script.
 *
 * Scans the first NumIdentifiers entries of Identifiers and compares names case-insensitively (strcasecmp
 * lowercases both characters before comparing).
 *
 * @param name  identifier name to look for
 * @return the matching identifier, or 0 if none has that name
 */
tIdentifier* cInputMapParser::lookupIdentifierName(const char* name)
{
    int i;
    for (i = 0; i < NumIdentifiers; i++) {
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
/**
 * Converts a config index into an input register number: index + 0x40.
 *
 * Registers 0x40..0x5F are the config values that cInputExec::getRegister reads through cInputExec::getConfig. The index is declared as a
 * pointer but is a plain number.
 *
 * @param varIndex  the config index (On Tour config)
 * @return the register number
 */
int cInputMapParser::configToRegister(int varIndex)
{
    return varIndex + 0x40;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", buttonToRegister__15cInputMapParserii);
#ifdef SKIP_ASM
/**
 * Converts a button and button modifier into an input register number: 0x60 + button x 6 + modifier.
 *
 * cInputExec::getRegister decodes these registers back into (button, modifier) for
 * getButton__10cInputExeci16eButtonModifiers; the 6 is On Tour's
 * kButtonModifier_Num.
 *
 * @param inputIndex  the button index (On Tour button)
 * @param modifier  the button modifier, 0..5 (On Tour eButtonModifiers)
 * @return the register number
 */
int cInputMapParser::buttonToRegister(int inputIndex, int modifier)
{
    return inputIndex * 6 + modifier + 0x60;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", readToken__15cInputMapParser);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// cInputMapParser::readToken: skips whitespace, '#' line directives and '//' comments, then reads one token into
// s->text / s->tok (/ s->value for numbers). The input is a byte stream (base, len, pos); peek/advance are inline
// helpers that each re-test the end of the buffer. In the number branch the lookahead character is kept in `c`:
// every advance is followed by a peek (also after the optional 'f' float suffix, whose re-read value is unused).
extern "C" void error__15cInputMapParserPCce(void* self, const char* fmt, ...);
extern char str_malformed_pre_processor_line[];
extern char str_Operator_plus_plus_not_defined[];
extern char str_Identifer_exceeds_64_characters[];
extern char str_Constant_exceeds_64_characters[];
extern char str_Malformed_floating_point_constant[];
extern char str_Unexpected_character_in_input_pct_c[];

struct sTok_321AF0 {
    unsigned char* base;    // 0x0
    int len;                // 0x4
    unsigned char* pos;     // 0x8
    char fname[0x80];       // 0xC
    int line;               // 0x8C
    int lineStart;          // 0x90
    int pad94;              // 0x94
    int tok;                // 0x98
    char text[0x40];        // 0x9C
    float value;            // 0xDC
};

static inline bool more_321AF0(sTok_321AF0* s)
{
    return s->pos < s->base + s->len;
}
// What the readers below return past the end of the file text (name ours).
enum { kEndOfText = -1 };
static inline int pk_321AF0(sTok_321AF0* s)
{
    return more_321AF0(s) ? *s->pos : kEndOfText;
}
// peek into a variable (statement form: the token loops keep the lookahead in `c`)
#define PKC_321AF0(v) { v = kEndOfText; if (more_321AF0(s)) v = *s->pos; }
static inline int pk1_321AF0(sTok_321AF0* s)
{
    return s->pos + 1 < s->base + s->len ? s->pos[1] : kEndOfText;
}
static inline void adv_321AF0(sTok_321AF0* s)
{
    if (s->pos < s->base + s->len) {
        s->pos++;
    }
}
static inline int isWh_321AF0(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}
static inline int isDig_321AF0(char c)
{
    return (unsigned)(c - '0') < 10;
}
static inline int isAlp_321AF0(char c)
{
    return (unsigned)(c - 'a') < 26 || (unsigned)(c - 'A') < 26;
}
static inline void blanks_321AF0(sTok_321AF0* s)
{
    while (isWh_321AF0(pk_321AF0(s)) && pk_321AF0(s) != kEndOfText && pk_321AF0(s) != '\n') adv_321AF0(s);
}

// append the current character to the token text (63 chars max) and advance
#define PUSHC_321AF0(c, msg)                \
    if (p - s->text >= 0x3F) {              \
        *p = 0;                             \
        error__15cInputMapParserPCce(s, msg);              \
        s->tok = 1;                         \
    }                                       \
    *p++ = c;                               \
    adv_321AF0(s);

/**
 * Reads the next token of the input-map script into CurrentToken, TokenText and TokenValue.
 *
 * Skips blanks, "//" comments and "#<line> "file"" tags (which set the line and file for errors). Recognises
 * the
 * operators, the function names max to sqrt and minradian, identifiers, and numbers (scanned with "%f"). The
 * "-"
 * case tests the next character for '+', copied from the "++" check: "-+" is rejected as "Operator '++' not
 * defined." while "--" passes.
 */
void cInputMapParser::readToken()
{
    sTok_321AF0* s = (sTok_321AF0*)this;
    int c;
    char* text;
    char* p;
    do {
        PKC_321AF0(c);
        if (c == '\n') {
            adv_321AF0(s);
            s->lineStart = 1;
            s->line++;
        } else if (c == '#' && s->lineStart) {
            adv_321AF0(s);
            blanks_321AF0(s);
            if (!isDig_321AF0(pk_321AF0(s))) {
                ((cInputMapParser*)s)->error(str_malformed_pre_processor_line);
                while (pk_321AF0(s) != '\n' && pk_321AF0(s) != kEndOfText) adv_321AF0(s);
            } else {
                s->line = 0;
                while (isDig_321AF0(pk_321AF0(s))) {
                    s->line = s->line * 10 + (pk_321AF0(s) - '0');
                    adv_321AF0(s);
                }
                blanks_321AF0(s);
                if (pk_321AF0(s) != '"') {
                    ((cInputMapParser*)s)->error(str_malformed_pre_processor_line);
                    while (pk_321AF0(s) != '\n' && pk_321AF0(s) != kEndOfText) adv_321AF0(s);
                    c = ' ';
                } else {
                    adv_321AF0(s);
                    char* fnameCursor = s->fname;
                    int n = 0;
                    for (;;) {
                        if (pk_321AF0(s) == '\n' || pk_321AF0(s) == kEndOfText) {
                            ((cInputMapParser*)s)->error(str_malformed_pre_processor_line);
                            adv_321AF0(s);
                            goto strdone_321AF0;
                        }
                        if (pk_321AF0(s) == '"') {
                            adv_321AF0(s);
                            goto strdone_321AF0;
                        }
                        if (n < 0x7F) {
                            *fnameCursor++ = pk_321AF0(s);
                            n++;
                        }
                        adv_321AF0(s);
                    }
                strdone_321AF0:
                    *fnameCursor = 0;
                    blanks_321AF0(s);
                    if (pk_321AF0(s) != '\n') {
                        ((cInputMapParser*)s)->error(str_malformed_pre_processor_line);
                        blanks_321AF0(s);
                    } else {
                        adv_321AF0(s);
                    }
                    PKC_321AF0(c);
                }
            }
        } else if (c == '/' && pk1_321AF0(s) == c) {
            adv_321AF0(s);
            adv_321AF0(s);
            while (pk_321AF0(s) != '\n' && pk_321AF0(s) != kEndOfText) adv_321AF0(s);
            s->lineStart = 0;
            c = ' ';
        } else {
            if (isWh_321AF0(c)) {
                adv_321AF0(s);
            }
        }
        text = s->text;
    } while (isWh_321AF0(c));

    p = text;
    s->lineStart = 0;
    PKC_321AF0(c);
    *p++ = c;
    if (c == kEndOfText) {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenEOF;
        return;
    }
    if (c == '!') {
        adv_321AF0(s);
        PKC_321AF0(c);
        if (c == '=') {
            *p++ = c;
            adv_321AF0(s);
            *p = 0;
            s->tok = cInputMapParser::kTokenNE;
        } else {
            *p = 0;
            s->tok = cInputMapParser::kTokenNot;
        }
    } else if (c == '+') {
        adv_321AF0(s);
        PKC_321AF0(c);
        if (c == '+') {
            *p++ = c;
            adv_321AF0(s);
            *p = 0;
            ((cInputMapParser*)s)->error(str_Operator_plus_plus_not_defined);
            s->tok = cInputMapParser::kTokenError;
        } else {
            *p = 0;
            s->tok = cInputMapParser::kTokenPlus;
        }
    } else if (c == '-') {
        adv_321AF0(s);
        PKC_321AF0(c);
        if (c == '+') {
            *p++ = c;
            adv_321AF0(s);
            *p = 0;
            ((cInputMapParser*)s)->error(str_Operator_plus_plus_not_defined);
            s->tok = cInputMapParser::kTokenError;
        } else {
            *p = 0;
            s->tok = cInputMapParser::kTokenMinus;
        }
    } else if (c == '.') {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenPeriod;
    } else if (c == '*') {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenMul;
    } else if (c == '/') {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenDiv;
    } else if (c == '=') {
        adv_321AF0(s);
        PKC_321AF0(c);
        if (c == '=') {
            *p++ = c;
            adv_321AF0(s);
            *p = 0;
            s->tok = cInputMapParser::kTokenEQ;
        } else {
            *p = 0;
            s->tok = cInputMapParser::kTokenAssign;
        }
    } else if (c == '<') {
        adv_321AF0(s);
        PKC_321AF0(c);
        if (c == '=') {
            *p++ = c;
            adv_321AF0(s);
            *p = 0;
            s->tok = cInputMapParser::kTokenLE;
        } else {
            *p = 0;
            s->tok = cInputMapParser::kTokenLS;
        }
    } else if (c == '>') {
        adv_321AF0(s);
        PKC_321AF0(c);
        if (c == '=') {
            *p++ = c;
            adv_321AF0(s);
            *p = 0;
            s->tok = cInputMapParser::kTokenGE;
        } else {
            *p = 0;
            s->tok = cInputMapParser::kTokenGR;
        }
    } else if (c == '&' && pk1_321AF0(s) == c) {
        adv_321AF0(s);
        *p++ = pk_321AF0(s);
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenAnd;
    } else if (c == '|' && pk1_321AF0(s) == c) {
        adv_321AF0(s);
        *p++ = pk_321AF0(s);
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenOr;
    } else if (c == '(') {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenOpenBracket;
    } else if (c == ')') {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenCloseBracket;
    } else if (c == ',') {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenComma;
    } else if (c == '?') {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenQuestion;
    } else if (c == ';') {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenSemicolon;
    } else if (c == ':') {
        adv_321AF0(s);
        *p = 0;
        s->tok = cInputMapParser::kTokenColon;
    } else if (isAlp_321AF0(c)) {
        // identifier or keyword
        adv_321AF0(s);
        for (;;) {
            PKC_321AF0(c);
            if (isAlp_321AF0(c) || isDig_321AF0(c) || c == '_') {
                PUSHC_321AF0(c, str_Identifer_exceeds_64_characters)
            } else {
                break;
            }
        }
        *p = 0;
        if (strcasecmp(text, "max") == 0) {
            s->tok = cInputMapParser::kTokenMax;
        } else if (strcasecmp(text, "min") == 0) {
            s->tok = cInputMapParser::kTokenMin;
        } else if (strcasecmp(text, "pow") == 0) {
            s->tok = cInputMapParser::kTokenPow;
        } else if (strcasecmp(text, "atan2") == 0) {
            s->tok = cInputMapParser::kTokenAtan2;
        } else if (strcasecmp(text, "atan") == 0) {
            s->tok = cInputMapParser::kTokenAtan;
        } else if (strcasecmp(text, "sin") == 0) {
            s->tok = cInputMapParser::kTokenSin;
        } else if (strcasecmp(text, "cos") == 0) {
            s->tok = cInputMapParser::kTokenCos;
        } else if (strcasecmp(text, "exp") == 0) {
            s->tok = cInputMapParser::kTokenExp;
        } else if (strcasecmp(text, "log") == 0) {
            s->tok = cInputMapParser::kTokenLog;
        } else if (strcasecmp(text, "floor") == 0) {
            s->tok = cInputMapParser::kTokenFloor;
        } else if (strcasecmp(text, "ceil") == 0) {
            s->tok = cInputMapParser::kTokenCeil;
        } else if (strcasecmp(text, "abs") == 0) {
            s->tok = cInputMapParser::kTokenAbs;
        } else if (strcasecmp(text, "sqrt") == 0) {
            s->tok = cInputMapParser::kTokenSqrt;
        } else if (strcasecmp(text, "minradian") == 0) {
            s->tok = cInputMapParser::kTokenMinRadian;
        } else {
            s->tok = cInputMapParser::kTokenIdent;
        }
    } else if (c == '+' || c == '-' || isDig_321AF0(c)) {
        // number: [sign] digits [. digits] [(E|e) [sign] digits] [f]
        adv_321AF0(s);
        for (;;) {
            PKC_321AF0(c);
            if (isDig_321AF0(c)) {
                PUSHC_321AF0(c, str_Constant_exceeds_64_characters)
            } else {
                break;
            }
        }
        if (c == '.' || c == 'E' || c == 'e') {
            if (c == '.') {
                do {
                    PUSHC_321AF0(c, str_Constant_exceeds_64_characters)
                    PKC_321AF0(c);
                } while (isDig_321AF0(c));
            }
            if (c == 'E' || c == 'e') {
                PUSHC_321AF0(c, str_Constant_exceeds_64_characters)
                PKC_321AF0(c);
                if (c == '-' || c == '+') {
                    PUSHC_321AF0(c, str_Constant_exceeds_64_characters)
                    PKC_321AF0(c);
                }
                if (!isDig_321AF0(c)) {
                    *p = 0;
                    ((cInputMapParser*)s)->error(str_Malformed_floating_point_constant);
                    s->tok = cInputMapParser::kTokenError;
                }
                do {
                    PUSHC_321AF0(c, str_Constant_exceeds_64_characters)
                    PKC_321AF0(c);
                } while (isDig_321AF0(c));
            }
        }
        if (c == 'f') {
            adv_321AF0(s);
            PKC_321AF0(c);
        }
        *p = 0;
        sscanf(text, "%f", &s->value);
        s->tok = cInputMapParser::kTokenConstant;
        return;
    } else {
        ((cInputMapParser*)s)->error(str_Unexpected_character_in_input_pct_c, c);
        *p = 0;
        adv_321AF0(s);
        s->tok = cInputMapParser::kTokenError;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseFile__15cInputMapParser);
#ifdef SKIP_ASM
extern "C" void parseStatement__15cInputMapParser(cInputMapParser* self);

/**
 * Parses the whole input-map script: reads the first token, then parses statements until end of file.
 */
void cInputMapParser::parseFile()
{
    readToken();
    while (CurrentToken != 0) {
        parseStatement();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseStatement__15cInputMapParser);
#ifdef SKIP_ASM
extern "C" void* parseExpression__15cInputMapParser(cInputMapParser* self);
extern char str_Expected_identifier_in_statement[];
extern char str_Button_name_used_as_identifier_pct_s[];
extern char str_Config_name_used_as_identifier_pct_s[];
extern char str_Duplicate_identifier_name_pct_s[];
extern char str_Expected_in_statement[];
extern char str_Expected_to_end_statement[];

/**
 * Parses one `name = expression;` statement of an input map and records it as a new identifier.
 *
 * The name must be an identifier token that is not a button name, a config name or an existing identifier. On
 * any error it reports through cInputMapParser::error() (for example "Expected '=' in statement.") and skips past
 * the next semicolon; NumIdentifiers only grows when the whole statement parsed.
 */
void cInputMapParser::parseStatement()
{
    if (CurrentToken != kTokenIdent) {
        error(str_Expected_identifier_in_statement);
        skipPastSemicolon();
        return;
    }
    char* name = TokenText;
    if (lookupButtonName(name) >= 0) {
        error(str_Button_name_used_as_identifier_pct_s, name);
        skipPastSemicolon();
        return;
    }
    if (lookupConfigName(name) >= 0) {
        error(str_Config_name_used_as_identifier_pct_s, name);
        skipPastSemicolon();
        return;
    }
    if (lookupIdentifierName(name) != 0) {
        error(str_Duplicate_identifier_name_pct_s, name);
        skipPastSemicolon();
        return;
    }
    tIdentifier* identifier = &Identifiers[NumIdentifiers];
    CurrentIdentifier = identifier;
    strcpy(identifier->Name, name);
    readToken();
    if (CurrentToken != kTokenAssign) {
        error(str_Expected_in_statement);
        skipPastSemicolon();
        return;
    }
    readToken();
    if ((identifier->Expression = (tParseNode*)parseExpression()) == 0) {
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

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseExpression__15cInputMapParser);
#ifdef SKIP_ASM
extern "C" void* parseOr__15cInputMapParser(cInputMapParser* self);
extern char str_Expected_in_expression_d[];

struct sExprNode_00323268 {
    int type;
    union {
        float value;
        sExprNode_00323268* cond;
    };
    sExprNode_00323268* a;
    sExprNode_00323268* b;
};

/**
 * Parses a conditional expression (cond ? a : b), folding it when the condition is a constant.
 *
 * @return the expression tree, or 0 after an error
 */
void* cInputMapParser::parseExpression()
{
    sExprNode_00323268* cond = (sExprNode_00323268*)parseOr();
    if (cond == 0) {
        return 0;
    }
    if (CurrentToken != kTokenQuestion) {
        return cond;
    }
    readToken();
    sExprNode_00323268* thenExpr = (sExprNode_00323268*)parseExpression();
    if (thenExpr == 0) {
        freeParseNode((tParseNode*)cond);
        return 0;
    }
    if (CurrentToken != kTokenColon) {
        error(str_Expected_in_expression_d);
        freeParseNode((tParseNode*)cond);
        freeParseNode((tParseNode*)thenExpr);
        return 0;
    }
    readToken();
    sExprNode_00323268* elseExpr = (sExprNode_00323268*)parseExpression();
    if (elseExpr == 0) {
        freeParseNode((tParseNode*)cond);
        freeParseNode((tParseNode*)thenExpr);
        return 0;
    }
    if (cond->type == kNodeConstant) {
        if (cond->value != 0.0f) {
            freeParseNode((tParseNode*)elseExpr);
            return thenExpr;
        }
        freeParseNode((tParseNode*)thenExpr);
        return elseExpr;
    }
    sExprNode_00323268* n = (sExprNode_00323268*)newParseNode();
    n->type = kNodeSelection;
    n->cond = cond;
    n->a = thenExpr;
    n->b = elseExpr;
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseOr__15cInputMapParser);
#ifdef SKIP_ASM
extern "C" void* parseAnd__15cInputMapParser(cInputMapParser* self);

/**
 * Parses an OR expression: one or more AND expressions joined by the `||` token (token 12).
 *
 * Folds constants (node type 4): a true constant operand turns the result into the constant 1.0 and a false one
 * is dropped. Other operands are joined into type-6 OR nodes taken from the node pool (cInputMapParser::newParseNode). If an
 * operand fails to parse, the nodes built so far are freed.
 *
 * @return the expression's parse node, or 0 on a parse error
 */
void* cInputMapParser::parseOr()
{
    tParseNode* left = (tParseNode*)parseAnd();
    if (left == 0) {
        return 0;
    }
    int isTrue = 0;
    if (left->Type == kNodeConstant && left->Value != 0.0f) {
        isTrue = 1;
    }
    while (CurrentToken == kTokenOr) {
        readToken();
        tParseNode* right = (tParseNode*)parseAnd();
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
                isTrue = 1;
            } else {
                freeParseNode(right);
            }
        } else if (left->Type == kNodeConstant) {
            freeParseNode(left);
            left = right;
        } else {
            tParseNode* n = (tParseNode*)newParseNode();
            n->Operand1 = left;
            n->Operand2 = right;
            n->Type = kNodeOr;
            left = n;
        }
    }
    return left;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseAnd__15cInputMapParser);
#ifdef SKIP_ASM
extern "C" void* parseCompare__15cInputMapParser(cInputMapParser* self);

/**
 * Parses a chain of "&&" operands, folding constants: a constant 0 makes the whole chain 0.
 *
 * @return the expression tree, or 0 after an error
 */
void* cInputMapParser::parseAnd()
{
    tParseNode* left = (tParseNode*)parseCompare();
    if (left == 0) {
        return 0;
    }
    int isFalse = 0;
    if (left->Type == kNodeConstant && left->Value == 0.0f) {
        isFalse = 1;
    }
    while (CurrentToken == kTokenAnd) {
        readToken();
        tParseNode* right = (tParseNode*)parseCompare();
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
                isFalse = 1;
            } else {
                freeParseNode(right);
                if (left->Type == kNodeConstant)
                    left->Value = 1.0f;
            }
        } else if (left->Type == kNodeConstant) {
            freeParseNode(left);
            left = right;
        } else {
            tParseNode* n = (tParseNode*)newParseNode();
            n->Operand1 = left;
            n->Operand2 = right;
            n->Type = kNodeAnd;
            left = n;
        }
    }
    return left;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseCompare__15cInputMapParser);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* parseSum__15cInputMapParser(cInputMapParser* self);

/**
 * Parses a chain of comparison operators; comparisons of two constants fold to 1.0 or 0.0.
 *
 * @return the expression tree, or 0 after an error
 */
// Parses a chain of comparison operators; comparisons of two constants are folded to 1.0/0.0.
void* cInputMapParser::parseCompare()
{
    tParseNode* left = (tParseNode*)parseSum();
    if (left == 0) {
        return 0;
    }
    for (;;) {
        int op;
        switch (CurrentToken) {
        case kTokenLS:
            op = kNodeLS;
            break;
        case kTokenLE:
            op = kNodeLE;
            break;
        case kTokenGE:
            op = kNodeGE;
            break;
        case kTokenGR:
            op = kNodeGR;
            break;
        case kTokenEQ:
            op = kNodeEQ;
            break;
        case kTokenNE:
            op = kNodeNE;
            break;
        default:
            return left;
        }
        readToken();
        tParseNode* right = (tParseNode*)parseSum();
        if (right == 0) {
            freeParseNode(left);
            return 0;
        }
        if (left->Type == kNodeConstant && right->Type == kNodeConstant) {
            switch (op) {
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
            tParseNode* n = (tParseNode*)newParseNode();
            n->Operand1 = left;
            n->Type = op;
            n->Operand2 = right;
            left = n;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseSum__15cInputMapParser);
#ifdef SKIP_ASM
extern "C" void* parseProduct__15cInputMapParser(cInputMapParser* self);

/**
 * Parses a chain of additions and subtractions, folding all constant operands into one constant.
 *
 * A subtracted constant is negated and added, so the chain keeps a single constant node.
 *
 * @return the expression tree, or 0 after an error
 */
void* cInputMapParser::parseSum()
{
    tParseNode* left = (tParseNode*)parseProduct();
    if (left == 0) {
        return 0;
    }
    tParseNode* konst = 0;
    if (left->Type == kNodeConstant) {
        konst = left;
    }
    for (;;) {
        int op;
        switch (CurrentToken) {
        case kTokenPlus:
            op = kNodeAdd;
            break;
        case kTokenMinus:
            op = kNodeSub;
            break;
        default:
            return left;
        }
        readToken();
        tParseNode* right = (tParseNode*)parseProduct();
        if (right == 0) {
            freeParseNode(left);
            return 0;
        }
        if (right->Type == kNodeConstant) {
            if (konst != 0) {
                switch (op) {
                case kNodeAdd:
                    konst->Value = konst->Value + right->Value;
                    break;
                case kNodeSub:
                    konst->Value = konst->Value - right->Value;
                    break;
                }
                freeParseNode(right);
            } else {
                konst = right;
                if (op == kNodeSub) {
                    right->Value = -right->Value;
                }
                tParseNode* n = (tParseNode*)newParseNode();
                n->Operand1 = left;
                n->Type = kNodeAdd;
                n->Operand2 = right;
                left = n;
            }
        } else {
            tParseNode* n = (tParseNode*)newParseNode();
            n->Operand1 = left;
            n->Type = op;
            n->Operand2 = right;
            left = n;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseProduct__15cInputMapParser);
#ifdef SKIP_ASM
extern "C" void* parseTerm__15cInputMapParser(cInputMapParser* self);

/**
 * Parses a chain of multiplications and divisions, folding all constant operands into one constant.
 *
 * A divisor constant is inverted and multiplied, so the chain keeps a single constant node.
 *
 * @return the expression tree, or 0 after an error
 */
void* cInputMapParser::parseProduct()
{
    tParseNode* left = (tParseNode*)parseTerm();
    if (left == 0) {
        return 0;
    }
    tParseNode* konst = 0;
    if (left->Type == kNodeConstant) {
        konst = left;
    }
    for (;;) {
        int op;
        switch (CurrentToken) {
        case kTokenMul:
            op = kNodeMul;
            break;
        case kTokenDiv:
            op = kNodeDiv;
            break;
        default:
            return left;
        }
        readToken();
        tParseNode* right = (tParseNode*)parseTerm();
        if (right == 0) {
            freeParseNode(left);
            return 0;
        }
        if (right->Type == kNodeConstant) {
            if (konst != 0) {
                switch (op) {
                case kNodeMul:
                    konst->Value = konst->Value * right->Value;
                    break;
                case kNodeDiv:
                    konst->Value = konst->Value / right->Value;
                    break;
                }
                freeParseNode(right);
            } else {
                konst = right;
                if (op == kNodeDiv) {
                    right->Value = 1.0f / right->Value;
                }
                tParseNode* n = (tParseNode*)newParseNode();
                n->Operand1 = left;
                n->Type = kNodeMul;
                n->Operand2 = right;
                left = n;
            }
        } else {
            tParseNode* n = (tParseNode*)newParseNode();
            n->Operand1 = left;
            n->Type = op;
            n->Operand2 = right;
            left = n;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseTerm__15cInputMapParser);
#ifdef SKIP_ASM
extern "C" void* parseBinaryFunc__15cInputMapParser9eNodeType(cInputMapParser* self, int op);
extern "C" void* parseUnaryFunc__15cInputMapParser9eNodeType(cInputMapParser* self, int op);
extern char str_Expected_modifier_after_button[];
extern char str_Illegal_modifier_on_button_pct_s[];
extern char str_Recursive_identifier_definition[];
extern char str_Illegal_modifier_on_reference_pct_s[];
extern char str_Unexpected_identifier_pct_s[];
extern char str_Expected_in_expression[];
extern char str_Expected_term_in_expression[];

struct sTermNode_3BD8 {
    int type;
    union {
        float value;
        int index;
        void* a;
    };
    int b;
};


/**
 * Parses a term: a button (with an optional ".modifier"), a config value, an identifier, a number, a unary
 * operator, a parenthesised expression or a function call.
 *
 * References to constant identifiers are inlined as constants; a reference to the identifier being defined is
 * an
 * error. Unary minus and "!" on constants are folded.
 *
 * @return the term's tree, or 0 after an error
 */
void* cInputMapParser::parseTerm()
{
    sTermNode_3BD8* node;
    sTermNode_3BD8* operand;
    char* name;
    int input;
    int mod;
    int cfg;
    tIdentifier* identifier;
    int type;

again:
    switch (CurrentToken) {
    case kTokenIdent:
        name = TokenText;
        input = lookupButtonName(name);
        if (input >= 0) {
            mod = kButtonModifier_Default;
            readToken();
            if (CurrentToken == kTokenPeriod) {
                readToken();
                if (CurrentToken != kTokenIdent) {
                    error(str_Expected_modifier_after_button);
                    return 0;
                }
                mod = lookupModifierName(name);
                if (mod == kButtonModifier_Num) {
                    error(str_Illegal_modifier_on_button_pct_s, name);
                    return 0;
                }
                readToken();
            }
            node = (sTermNode_3BD8*)newParseNode();
            node->type = kNodeButton;
            node->index = input;
            node->b = mod;
            return node;
        }
        cfg = lookupConfigName(name);
        if (cfg >= 0) {
            readToken();
            node = (sTermNode_3BD8*)newParseNode();
            node->type = kNodeConfig;
            node->index = cfg;
            return node;
        }
        identifier = lookupIdentifierName(name);
        if (identifier != 0) {
            int mod2;
            readToken();
            if ((tIdentifier*)identifier == CurrentIdentifier) {
                error(str_Recursive_identifier_definition);
                return 0;
            }
            mod2 = kButtonModifier_Default;
            if (CurrentToken == kTokenPeriod) {
                readToken();
                if (CurrentToken != kTokenIdent) {
                    error(str_Expected_modifier_after_button);
                    return 0;
                }
                mod2 = lookupModifierName(name);
                if (mod2 == kButtonModifier_Num) {
                    error(str_Illegal_modifier_on_reference_pct_s, name);
                    return 0;
                }
                readToken();
            }
            type = ((sTermNode_3BD8*)identifier->Expression)->type;
            if (type == kNodeConstant) {
                node = (sTermNode_3BD8*)newParseNode();
                node->type = type;
                node->value = ((sTermNode_3BD8*)identifier->Expression)->value;
                return node;
            }
            node = (sTermNode_3BD8*)newParseNode();
            node->type = kNodeReference;
            node->a = identifier;
            node->b = mod2;
            return node;
        }
        error(str_Unexpected_identifier_pct_s, name);
        return 0;
    case kTokenConstant:
        node = (sTermNode_3BD8*)newParseNode();
        node->type = kNodeConstant;
        node->value = TokenValue;
        readToken();
        return node;
    case kTokenPlus:
        readToken();
        goto again;
    case kTokenMinus:
        readToken();
        operand = (sTermNode_3BD8*)parseTerm();
        if (operand == 0)
            return 0;
        if (operand->type == kNodeConstant) {
            operand->value = -operand->value;
            return operand;
        }
        node = (sTermNode_3BD8*)newParseNode();
        node->type = kNodeNeg;
        node->a = operand;
        return node;
    case kTokenNot:
        readToken();
        operand = (sTermNode_3BD8*)parseTerm();
        if (operand == 0)
            return 0;
        if (operand->type == kNodeConstant) {
            operand->value = operand->value == 0.0f ? 1.0f : 0.0f;
            return operand;
        }
        node = (sTermNode_3BD8*)newParseNode();
        node->type = kNodeNot;
        node->a = operand;
        return node;
    case kTokenOpenBracket:
        readToken();
        node = (sTermNode_3BD8*)parseExpression();
        if (CurrentToken != kTokenCloseBracket) {
            error(str_Expected_in_expression);
            freeParseNode((tParseNode*)node);
            return 0;
        }
        readToken();
        return node;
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

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseBinaryFunc__15cInputMapParser9eNodeType);
#ifdef SKIP_ASM
extern char str_Expected_in_expression_b[];
extern char str_Expected_in_expression_c[];

static inline float pow_4138(float x, float y)
{
    return expf(logf(x) * y);
}

static inline float atan2_4138(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f) {
            return y;
        }
        if (y >= 0.0f) {
            return 1.5707964f;
        }
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f) {
            a += 3.1415927f;
        } else {
            a -= 3.1415927f;
        }
    }
    return a;
}

/**
 * Parses the "(a, b)" arguments of max, min, pow or atan2, folding the call when both are constants.
 *
 * When the second argument fails to parse, the first argument's tree is not freed.
 *
 * @param op  the node type to build (On Tour eNodeType type)
 * @return the call's tree, or 0 after an error
 */
void* cInputMapParser::parseBinaryFunc(int op)
{
    if (CurrentToken != kTokenOpenBracket) {
        error(str_Expected_in_expression_b);
        return 0;
    }
    readToken();
    tParseNode* firstArg = (tParseNode*)parseExpression();
    if (firstArg == 0) {
        return 0;
    }
    if (CurrentToken != kTokenComma) {
        error(str_Expected_in_expression_c);
        freeParseNode(firstArg);
        return 0;
    }
    readToken();
    tParseNode* secondArg = (tParseNode*)parseExpression();
    if (secondArg == 0) {
        return 0;
    }
    if (CurrentToken != kTokenCloseBracket) {
        error(str_Expected_in_expression);
        freeParseNode(firstArg);
        freeParseNode(secondArg);
        return 0;
    }
    readToken();
    if (firstArg->Type == kNodeConstant && secondArg->Type == kNodeConstant) {
        switch (op) {
        case kNodeMin:
            firstArg->Value = MinOf(secondArg->Value, firstArg->Value);
            break;
        case kNodeMax:
            firstArg->Value = MaxOf(secondArg->Value, firstArg->Value);
            break;
        case kNodePow:
            firstArg->Value = pow_4138(firstArg->Value, secondArg->Value);
            break;
        case kNodeAtan2:
            firstArg->Value = atan2_4138(firstArg->Value, secondArg->Value);
            break;
        }
        freeParseNode(secondArg);
        return firstArg;
    }
    tParseNode* n = (tParseNode*)newParseNode();
    n->Type = op;
    n->Operand1 = firstArg;
    n->Operand2 = secondArg;
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", parseUnaryFunc__15cInputMapParser9eNodeType);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

static inline float floor_43A0(float x)
{
    float t = TruncF(x);
    if (x < t) {
        t -= 1.0f;
    }
    return t;
}

static inline float ceil_43A0(float x)
{
    float t = TruncF(x);
    if (t < x) {
        t += 1.0f;
    }
    return t;
}

/**
 * Parses the "(x)" argument of a one-argument function (atan to sqrt, minradian), folding a constant
 * argument.
 *
 * "minradian" wraps an angle into [-pi, pi).
 *
 * @param op  the node type to build (On Tour eNodeType type)
 * @return the call's tree, or 0 after an error
 */
// Parses "(expr)" after a unary function name; constant arguments are folded immediately.
void* cInputMapParser::parseUnaryFunc(int op)
{
    if (CurrentToken != kTokenOpenBracket) {
        error(str_Expected_in_expression_b);
        return 0;
    }
    readToken();
    tParseNode* operand = (tParseNode*)parseExpression();
    if (operand == 0) {
        return 0;
    }
    if (CurrentToken != kTokenCloseBracket) {
        error(str_Expected_in_expression);
        freeParseNode(operand);
        return 0;
    }
    readToken();
    if (operand->Type == kNodeConstant) {
        switch (op) {
        case kNodeAtan:
            operand->Value = func_0031C228(operand->Value);
            break;
        case kNodeSin:
            operand->Value = fSin(operand->Value);
            break;
        case kNodeCos:
            operand->Value = fCos(operand->Value);
            break;
        case kNodeExp:
            operand->Value = expf(operand->Value);
            break;
        case kNodeLog:
            operand->Value = logf(operand->Value);
            break;
        case kNodeFloor:
            operand->Value = floor_43A0(operand->Value);
            break;
        case kNodeCeil:
            operand->Value = ceil_43A0(operand->Value);
            break;
        case kNodeAbs:
            operand->Value = AbsF(operand->Value);
            break;
        case kNodeSqrt:
            operand->Value = SqrtF(operand->Value);
            break;
        case kNodeMinRadian: {
            float x = operand->Value;
            operand->Value = x - floor_43A0(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
            break;
        }
        }
        return operand;
    }
    tParseNode* n = (tParseNode*)newParseNode();
    n->Type = op;
    n->Operand1 = operand;
    return n;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", compileStatement__15cInputMapParserPCcP12tInputOpCodei16eButtonModifiers);
#ifdef SKIP_ASM
extern "C" int compileParseNode__15cInputMapParserP10tParseNodeRiP12tInputOpCodei16eButtonModifiers(
    cInputMapParser* self, tParseNode* node, int* src, void* code, int cap, int a5);
extern char str_unknown_identifier_pct_s[];
extern char str_opcode_buffer_overflow[];

/**
 * Compiles a named statement of the map into op-codes, ending them with a space (0x20) terminator.
 *
 * @param name  the statement's identifier (On Tour id)
 * @param out  the op-code buffer (On Tour codes)
 * @param max  room left in the buffer, in op-codes (On Tour clen)
 * @param defaultModifier  button modifier for buttons and references without one
 * @return the number of op-codes written including the terminator, or -1 on an unknown name or a full buffer
 */
// Compiles one named statement into out (space-terminated); returns the new length or -1.
int cInputMapParser::compileStatement(const char* name, int* out, int max, int defaultModifier)
{
    tIdentifier* ident = lookupIdentifierName(name);
    if (ident == 0) {
        error(str_unknown_identifier_pct_s, name);
        return -1;
    }
    int sep = ' ';
    int state = 0;
    int n = this->compileParseNode((tParseNode*)((void*)ident->Expression), &state, out, max,
            defaultModifier);
    max -= n;
    out += n;
    if (max <= 0) {
        error(str_opcode_buffer_overflow);
        return -1;
    }
    *out = sep;
    return n + 1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", compileParseNode__15cInputMapParserP10tParseNodeRiP12tInputOpCodei16eButtonModifiers);
#ifdef SKIP_ASM
extern char str_failed_to_allocate_temporary_register[];
extern char str_branch_offset_overflow[];

/**
 * Compiles an expression tree into op-codes whose result lands in a register, allocating one when needed.
 *
 * Constants load a value (two words); buttons and configs are read straight from their register when no
 * target
 * is given; references compile their identifier's expression; selections compile to a conditional jump, the
 * then
 * branch, a jump and the else branch; operators go to compileBinaryNode() or compileUnaryNode().
 *
 * @param node  the tree
 * @param dst  the result register in and out; -1 lets the node pick one (On Tour int& reg)
 * @param vcode  where to write the op-codes (On Tour const tInputOpCode* codes)
 * @param cap  room left in op-codes (On Tour clen)
 * @param defaultModifier  button modifier for buttons and references without one
 * @return the number of op-codes written, or -1 on error
 */
int cInputMapParser::compileParseNode(tParseNode* node, int* dst, void* vcode, int cap, int defaultModifier)
{
    tInputOpCode* code = (tInputOpCode*)vcode;
    switch (node->Type) {
    case cInputMapParser::kNodeConstant:
        if (*dst < 0) {
            if (NumFreeRegisters > 0) {
                *dst = FreeRegisters[--NumFreeRegisters];
            }
            if (*dst < 0) {
                error(str_failed_to_allocate_temporary_register);
                return -1;
            }
        }
        if (cap < 2) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        code->Binary.opcode = kInputOpCodeLoad;
        code->Binary.dest = *dst;
        code->Binary.operand1 = 0;
        code->Binary.operand2 = 0;
        code[1].Float.value = node->Value;
        return 2;
    case cInputMapParser::kNodeReference:
        return compileParseNode(node->Identifier->Expression, dst, code, cap,
                                                node->Modifier != kButtonModifier_Default ? node->Modifier
                                                                                          : defaultModifier);
    case cInputMapParser::kNodeButton: {
        int idx = buttonToRegister(node->Index,
                                         node->Modifier == kButtonModifier_Default ? defaultModifier : node->Modifier);
        if (*dst == cInputMapParser::kNoRegister) {
            *dst = idx;
            return 0;
        }
        if (cap <= 0) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        code->Binary.opcode = kInputOpCodeMove;
        code->Binary.dest = *dst;
        code->Binary.operand1 = idx;
        code->Binary.operand2 = 0;
        return 1;
    }
    case cInputMapParser::kNodeConfig:
        if (*dst == cInputMapParser::kNoRegister) {
            *dst = configToRegister(node->Index);
            return 0;
        }
        if (cap <= 0) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        code->Binary.opcode = kInputOpCodeMove;
        code->Binary.dest = *dst;
        code->Binary.operand1 = configToRegister(node->Index);
        code->Binary.operand2 = 0;
        return 1;
    case cInputMapParser::kNodeSelection: {
        int cond = cInputMapParser::kNoRegister;
        int condLen = compileParseNode(node->Operand1, &cond, code, cap, defaultModifier);
        if (condLen < 0) {
            return -1;
        }
        code += condLen;
        cap -= condLen;
        if (cap <= 0) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        unsigned int reg = cond;
        code->Branch.opcode = kInputOpCodeBranchFalse;
        code->Branch.operand = reg;
        if (reg < 0x40) {
            FreeRegisters[NumFreeRegisters++] = reg;
        }
        cap--;
        int thenLen = compileParseNode(node->Operand2, dst, code + 1, cap, defaultModifier);
        if (thenLen < 0) {
            return -1;
        }
        if (thenLen + 1 > 0xFFFF) {
            error(str_branch_offset_overflow);
            return -1;
        }
        code->Branch.offset = thenLen + 1;
        code += thenLen + 1;
        cap -= thenLen;
        if (cap <= 0) {
            error(str_opcode_buffer_overflow);
            return -1;
        }
        code->Branch.opcode = kInputOpCodeBranch;
        code->Branch.operand = 0;
        int elseLen = compileParseNode(node->Operand3, dst, code + 1, cap - 1, defaultModifier);
        if (elseLen < 0) {
            return -1;
        }
        if (elseLen > 0xFFFF) {
            error(str_branch_offset_overflow);
            return -1;
        }
        code->Branch.offset = elseLen;
        return condLen + thenLen + elseLen + 2;
    }
    case cInputMapParser::kNodeOr:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeOr, defaultModifier);
    case cInputMapParser::kNodeAnd:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeAnd, defaultModifier);
    case cInputMapParser::kNodeGR:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeGR, defaultModifier);
    case cInputMapParser::kNodeGE:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeGE, defaultModifier);
    case cInputMapParser::kNodeLS:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeLS, defaultModifier);
    case cInputMapParser::kNodeLE:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeLE, defaultModifier);
    case cInputMapParser::kNodeEQ:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeEQ, defaultModifier);
    case cInputMapParser::kNodeNE:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeNE, defaultModifier);
    case cInputMapParser::kNodeAdd:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeAdd, defaultModifier);
    case cInputMapParser::kNodeSub:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeSub, defaultModifier);
    case cInputMapParser::kNodeMul:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeMul, defaultModifier);
    case cInputMapParser::kNodeDiv:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeDiv, defaultModifier);
    case cInputMapParser::kNodeMax:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeMax, defaultModifier);
    case cInputMapParser::kNodeMin:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeMin, defaultModifier);
    case cInputMapParser::kNodePow:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodePow, defaultModifier);
    case cInputMapParser::kNodeAtan2:
        return compileBinaryNode(node, dst, code, cap, kInputOpCodeAtan2, defaultModifier);
    case cInputMapParser::kNodeAtan:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeAtan, defaultModifier);
    case cInputMapParser::kNodeSin:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeSin, defaultModifier);
    case cInputMapParser::kNodeCos:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeCos, defaultModifier);
    case cInputMapParser::kNodeExp:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeExp, defaultModifier);
    case cInputMapParser::kNodeLog:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeLog, defaultModifier);
    case cInputMapParser::kNodeFloor:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeFloor, defaultModifier);
    case cInputMapParser::kNodeCeil:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeCeil, defaultModifier);
    case cInputMapParser::kNodeAbs:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeAbs, defaultModifier);
    case cInputMapParser::kNodeSqrt:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeSqrt, defaultModifier);
    case cInputMapParser::kNodeMinRadian:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeMinRadian, defaultModifier);
    case cInputMapParser::kNodeNeg:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeNeg, defaultModifier);
    case cInputMapParser::kNodeNot:
        return compileUnaryNode(node, dst, code, cap, kInputOpCodeNot, defaultModifier);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", compileBinaryNode__15cInputMapParserP10tParseNodeRiP12tInputOpCodei13eInputOpCodes16eButtonModifiers);
#ifdef SKIP_ASM
/**
 * Compiles both operands of a binary operator, frees their temporary registers and emits the operation.
 *
 * @param node  the operator's tree node
 * @param dst  the result register in and out; a negative value allocates one (On Tour int& reg)
 * @param code  where to write the op-codes
 * @param cap  room left in op-codes (On Tour clen)
 * @param op  the op-code to emit (On Tour eInputOpCodes opcode)
 * @param defaultModifier  button modifier passed down to the operands
 * @return the number of op-codes written, or -1 on error
 */
int cInputMapParser::compileBinaryNode(tParseNode* node, int* dst, tInputOpCode* code, int cap, int op,
                                       int defaultModifier)
{
    int src = -1;
    int srcLen = compileParseNode(node->Operand1, &src, code, cap, defaultModifier);
    if (srcLen < 0) {
        return -1;
    }
    code += srcLen;
    cap -= srcLen;
    int argReg = -1;
    int argLen = compileParseNode(node->Operand2, &argReg, code, cap, defaultModifier);
    if (argLen < 0) {
        return -1;
    }
    code += argLen;
    cap -= argLen;
    if ((unsigned int)argReg < 0x40) {
        FreeRegisters[NumFreeRegisters++] = argReg;
    }
    if ((unsigned int)src < 0x40) {
        FreeRegisters[NumFreeRegisters++] = src;
    }
    if (*dst < 0) {
        if (NumFreeRegisters > 0) {
            *dst = FreeRegisters[--NumFreeRegisters];
        }
        if (*dst < 0) {
            error(str_failed_to_allocate_temporary_register);
            return -1;
        }
    }
    if (cap <= 0) {
        error(str_opcode_buffer_overflow);
        return -1;
    }
    code->Binary.opcode = op;
    code->Binary.dest = *dst;
    code->Binary.operand1 = src;
    code->Binary.operand2 = argReg;
    return srcLen + argLen + 1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", compileUnaryNode__15cInputMapParserP10tParseNodeRiP12tInputOpCodei13eInputOpCodes16eButtonModifiers);
#ifdef SKIP_ASM
/**
 * Compiles the operand of a unary operator, frees its temporary register and emits the operation.
 *
 * @param node  the operator's tree node
 * @param dst  the result register in and out; a negative value allocates one (On Tour int& reg)
 * @param code  where to write the op-codes
 * @param cap  room left in op-codes (On Tour clen)
 * @param op  the op-code to emit (On Tour eInputOpCodes opcode)
 * @param defaultModifier  button modifier passed down to the operand
 * @return the number of op-codes written, or -1 on error
 */
int cInputMapParser::compileUnaryNode(tParseNode* node, int* dst, tInputOpCode* code, int cap, int op,
                                      int defaultModifier)
{
    tParseNode* operand = node->Operand1;
    int src = -1;
    int n = compileParseNode(operand, &src, code, cap, defaultModifier);
    if (n < 0) {
        return -1;
    }
    code += n;
    cap -= n;
    if ((unsigned int)src < 0x40) {
        FreeRegisters[NumFreeRegisters++] = src;
    }
    if (*dst < 0) {
        if (NumFreeRegisters > 0) {
            *dst = FreeRegisters[--NumFreeRegisters];
        }
        if (*dst < 0) {
            error(str_failed_to_allocate_temporary_register);
            return -1;
        }
    }
    if (cap <= 0) {
        error(str_opcode_buffer_overflow);
        return -1;
    }
    code->Binary.opcode = op;
    code->Binary.dest = *dst;
    code->Binary.operand1 = src;
    code->Binary.operand2 = 0;
    return n + 1;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", __10cInputExec);
#ifdef SKIP_ASM
/**
 * Constructs an input map evaluator: sets its default button modifier to 0.
 *
 * cInputMap::getValue, cInputMap::getState and their modifier overloads build a local evaluator before running
 * cInputExec::execute.
 */
cInputExec::cInputExec()
{
    DefaultButtonModifier = 0;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", getRegister__10cInputExeci);
#ifdef SKIP_ASM
extern "C" float getButton__10cInputExeci16eButtonModifiers(void* self, int idx, int sel);
extern "C" float getConfig__10cInputExeci(cInputExec* self, int a1);

/**
 * Reads an input register: a temporary, a config value or a button.
 *
 * Registers 0..0x3F are the temporaries (+0x8), 0x40..0x5F the config values (cInputExec::getConfig) and 0x60.. buttons: id -
 * 0x60 is split into button = n / 6 and modifier = n % 6 for getButton__10cInputExeci16eButtonModifiers. Numbers from
 * 0x60 + 924 up read as 0.
 *
 * @param id  the register number
 * @return the register's value
 */
float cInputExec::getRegister(unsigned int id)
{
    if (id < 0x40) {
        return Temp[id];
    }
    if (id - 0x40 < 0x20) {
        return getConfig(id - 0x40);
    }
    id -= 0x60;
    if (id < 924) {
        return getButton((int)id / 6, (int)id % 6);
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", getTempReg__10cInputExeci);
#ifdef SKIP_ASM
/**
 * Returns the address of one of an input map evaluator's temporary registers.
 *
 * Temporaries are the 64 floats of Temp; no range check.
 *
 * @param i  the temporary register index
 * @return the register's address
 */
void* cInputExec::getTempReg(int i)
{
    return &Temp[i];
}
#endif

//100%
INCLUDE_ASM("input/inputparse", getButton__10cInputExeci16eButtonModifiers);
#ifdef SKIP_ASM
static inline unsigned int GetA3252F8(cInputPad* l, int idx)
{
    if (idx < l->NumButtons) {
        return ((unsigned int)((&l->Buttons[0]))[idx].IsPressed);
    }
    return 0;
}

static inline unsigned int GetB3252F8(cInputPad* l, int idx)
{
    if (idx < l->NumButtons) {
        return ((unsigned int)((&l->Buttons[0]))[idx].IsReleased);
    }
    return 0;
}

static inline unsigned int GetC3252F8(cInputPad* l, int idx)
{
    if (idx < l->NumButtons) {
        return ((unsigned int)((&l->Buttons[0]))[idx].IsHeld);
    }
    return 0;
}

static inline unsigned int GetD3252F8(cInputPad* l, int idx)
{
    if (idx < l->NumButtons) {
        return ((unsigned int)((&l->Buttons[0]))[idx].IsRepeated);
    }
    return 0;
}

// PORT: the unit declares getButton__10cInputExeci16eButtonModifiers as (void*, int, int); the definition takes an
// unsigned kind.

/**
 * Reads one button of the pad being evaluated, as its analogue value or as one of its state flags.
 *
 * @p kind (eButtonModifiers) picks the field of button @p idx of the pad (+0x4): kButtonModifier_Value the value, Held
 * (+0xC), Pressed (+0x4), Released (+0x8) or Repeat (+0x10) the flag converted to 0.0 / 1.0. kButtonModifier_Default
 * uses the evaluator's default modifier (+0x0) instead; if that is itself the default it recurses forever. A button
 * past the pad's count, or an unknown kind, reads 0.
 *
 * @param idx  the button index
 * @param kind  the button modifier (eButtonModifiers)
 * @return the value
 */
float cInputExec::getButton(int idx, unsigned int kind)
{
    switch (kind) {
    case kButtonModifier_Value:
        if (idx < Pad->NumButtons) {
            return ((&Pad->Buttons[0]))[idx].Value;
        }
        break;
    case kButtonModifier_Held:
        return (float)GetC3252F8((Pad), idx);
    case kButtonModifier_Pressed:
        return (float)GetA3252F8((Pad), idx);
    case kButtonModifier_Released:
        return (float)GetB3252F8((Pad), idx);
    case kButtonModifier_Repeat:
        return (float)GetD3252F8((Pad), idx);
    case kButtonModifier_Default:
        return getButton(idx, DefaultButtonModifier);
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", getConfig__10cInputExeci);
#ifdef SKIP_ASM
/**
 * Returns one of an input map evaluator's config values; config 0 always reads 0.
 *
 * The values are the floats of Config. cInputMap::getValue1 and cInputMap::getState1 fill configs 1..8.
 *
 * @param varIndex  the config index
 * @return the value, or 0.0 for config 0
 */
float cInputExec::getConfig(int varIndex)
{
    if (varIndex == 0) {
        return 0.0f;
    }
    return Config[varIndex];
}
#endif

//100%
INCLUDE_ASM("input/inputparse", execute__10cInputExecP9cInputPadP12tInputOpCode);
#ifdef SKIP_ASM
/**
 * Runs a compiled input map statement against a controller pad and returns its result.
 *
 * Stores @p list as the evaluator's Pad and steps through the op-codes from @p code until op 32 (End). The op
 * numbers are On Tour's eInputOpCodes: 0 Load (the next word is a float constant), 1 Move, 2 BranchFalse and 3 Branch
 * (relative jumps), 4 Or, 5 And, 6..11 the comparisons (>, >=, <, <=, ==, !=) giving 1.0 or 0.0, 12..15 + - x /, 16
 * Max, 17 Min, 18 Pow (computed as exp(log(x) x y), so a negative base gives NaN), 19 Atan2, 20 Atan, 21 Sin, 22 Cos,
 * 23 Exp, 24 Log, 25 Floor, 26 Ceil, 27 Abs, 28 Sqrt, 29 MinRadian (wraps an angle into [-pi, pi)), 30 Neg and 31 Not.
 * Operands are read with cInputExec::getRegister and results written through cInputExec::getTempReg. Unknown op-codes are skipped. The
 * encoder is cInputMapParser::compileParseNode.
 *
 * @param list  the controller pad to read (On Tour cInputPad*)
 * @param code  the statement's op-codes (On Tour program)
 * @return the value of register 0 when End is reached
 */
// Runs one compiled input expression (see cInputMapParser::compileParseNode for the encoder); returns register 0.
float cInputExec::execute(cInputPad* list, tInputOpCode* code)
{
    int pc = 0;
    int done = 0;
    Pad = (cInputPad*)list;
    do {
        const tInputOpCode* ins = &code[pc];
        pc++;
        switch (ins->Base.opcode) {
        case kInputOpCodeLoad: {
            float* destSlot = (float*)getTempReg(ins->Load.dest);
            *destSlot = code[pc++].Float.value;
            break;
        }
        case kInputOpCodeMove: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = getRegister(ins->Unary.operand);
            break;
        }
        case kInputOpCodeBranchFalse:
            if (getRegister(ins->Branch.operand) != 0.0f) {
                break;
            }
        case kInputOpCodeBranch:
            pc += ins->Branch.offset;
            break;
        case kInputOpCodeOr: {
            unsigned int boolResult = 0;
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            if (getRegister(ins->Binary.operand1) != 0.0f
                || getRegister(ins->Binary.operand2) != 0.0f) {
                boolResult = 1;
            }
            *destSlot = boolResult;
            break;
        }
        case kInputOpCodeAnd: {
            unsigned int boolResult = 0;
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            if (getRegister(ins->Binary.operand1) != 0.0f
                && getRegister(ins->Binary.operand2) != 0.0f) {
                boolResult = 1;
            }
            *destSlot = boolResult;
            break;
        }
        case kInputOpCodeGR: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = (lhs > getRegister(ins->Binary.operand2)) ? 1.0f : 0.0f;
            break;
        }
        case kInputOpCodeGE: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = (lhs >= getRegister(ins->Binary.operand2)) ? 1.0f : 0.0f;
            break;
        }
        case kInputOpCodeLS: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = (lhs < getRegister(ins->Binary.operand2)) ? 1.0f : 0.0f;
            break;
        }
        case kInputOpCodeLE: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = (lhs <= getRegister(ins->Binary.operand2)) ? 1.0f : 0.0f;
            break;
        }
        case kInputOpCodeEQ: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = (lhs == getRegister(ins->Binary.operand2)) ? 1.0f : 0.0f;
            break;
        }
        case kInputOpCodeNE: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = (lhs != getRegister(ins->Binary.operand2)) ? 1.0f : 0.0f;
            break;
        }
        case kInputOpCodeAdd: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = lhs + getRegister(ins->Binary.operand2);
            break;
        }
        case kInputOpCodeSub: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = lhs - getRegister(ins->Binary.operand2);
            break;
        }
        case kInputOpCodeMul: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = lhs * getRegister(ins->Binary.operand2);
            break;
        }
        case kInputOpCodeDiv: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = lhs / getRegister(ins->Binary.operand2);
            break;
        }
        case kInputOpCodeMax: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            *destSlot = (getRegister(ins->Binary.operand1)
                         > getRegister(ins->Binary.operand2))
                ? getRegister(ins->Binary.operand1)
                : getRegister(ins->Binary.operand2);
            break;
        }
        case kInputOpCodeMin: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            *destSlot = (getRegister(ins->Binary.operand1)
                         < getRegister(ins->Binary.operand2))
                ? getRegister(ins->Binary.operand1)
                : getRegister(ins->Binary.operand2);
            break;
        }
        case kInputOpCodePow: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = pow_4138(lhs, getRegister(ins->Binary.operand2));
            break;
        }
        case kInputOpCodeAtan2: {
            float* destSlot = (float*)getTempReg(ins->Binary.dest);
            float lhs = getRegister(ins->Binary.operand1);
            *destSlot = atan2_4138(lhs, getRegister(ins->Binary.operand2));
            break;
        }
        case kInputOpCodeAtan: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = func_0031C228(getRegister(ins->Unary.operand));
            break;
        }
        case kInputOpCodeSin: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = fSin(getRegister(ins->Unary.operand));
            break;
        }
        case kInputOpCodeCos: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = fCos(getRegister(ins->Unary.operand));
            break;
        }
        case kInputOpCodeExp: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = expf(getRegister(ins->Unary.operand));
            break;
        }
        case kInputOpCodeLog: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = logf(getRegister(ins->Unary.operand));
            break;
        }
        case kInputOpCodeFloor: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = floor_43A0(getRegister(ins->Unary.operand));
            break;
        }
        case kInputOpCodeCeil: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = ceil_43A0(getRegister(ins->Unary.operand));
            break;
        }
        case kInputOpCodeAbs: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = AbsF(getRegister(ins->Unary.operand));
            break;
        }
        case kInputOpCodeSqrt: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = SqrtF(getRegister(ins->Unary.operand));
            break;
        }
        case kInputOpCodeMinRadian: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            float x = getRegister(ins->Unary.operand);
            *destSlot = x - floor_43A0(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
            break;
        }
        case kInputOpCodeNeg: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = -getRegister(ins->Unary.operand);
            break;
        }
        case kInputOpCodeNot: {
            float* destSlot = (float*)getTempReg(ins->Unary.dest);
            *destSlot = (getRegister(ins->Unary.operand) == 0.0f) ? 1.0f : 0.0f;
            break;
        }
        case kInputOpCodeEnd:
            done = 1;
            break;
        }
    } while (!done);
    return getRegister(0);
}
#endif

//100%
INCLUDE_ASM("input/inputparse", loadFileSize__18cInputPreProcessorPCcPi);
#ifdef SKIP_ASM
void cMemMan_free(void* ptr);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void* func_0041605C(void* dst, const void* src, int n);
extern "C" char* strrchr(const char* s, int c);
extern "C" char* strncpy(char* dst, const char* src, unsigned int n);
// PORT: readFile__18cInputPreProcessorPCcT1 is declared (void*, int, int) later in the unit; this caller passes two
// strings.
void cInputPreProcessor_readFile_s(void* self, char* dir, char* file) __asm__("readFile__18cInputPreProcessorPCcT1");


/**
 * Loads an input-map file with its "#include"s expanded and returns the result in a new buffer.
 *
 * Splits @p path into directory and file name, runs readFile() into a growing "PreProcBuf", then copies the
 * text
 * into a block tagged with @p path.
 *
 * @param path  the file to load (On Tour fn)
 * @param outSize  receives the text's size in bytes
 * @return the preprocessed text (not null-terminated)
 */
void* cInputPreProcessor::loadFileSize(const char* path, int* outSize)
{
    char dir[128];
    char file[32];
    OutputTop = 0;
    OutputLen = 0x800;
    OutputBuf = (char*)operator_new_tag(0x800, "PreProcBuf", 0, 0);
    char* lastSlash = strrchr(path, '/');
    if (lastSlash != 0) {
        lastSlash++;
        int n = lastSlash - path;
        strncpy(dir, path, n);
        dir[n] = 0;
        strcpy(file, lastSlash);
    } else {
        dir[0] = 0;
        strcpy(file, path);
    }
    cInputPreProcessor_readFile_s((this), dir, file);
    void* out = operator_new_tag(OutputTop, path, 0x100, 0);
    func_0041605C(out, OutputBuf, OutputTop);
    if (OutputBuf != 0) {
        cMemMan_free(OutputBuf);
    }
    *outSize = OutputTop;
    return out;
}
#endif

//100%
INCLUDE_ASM("input/inputparse", readFile__18cInputPreProcessorPCcT1);
#ifdef SKIP_ASM
extern "C" void readChar__18cInputPreProcessorR12tInputSource(cInputPreProcessor* self, tInputSource* s);
extern "C" void writeTagLine__18cInputPreProcessoriPCc(cInputPreProcessor* self, int a1, int a2);
extern "C" bool copyLine__18cInputPreProcessorR12tInputSourcePCcT2(cInputPreProcessor* self, tInputSource* s, int a2,
    int a3);
extern "C" unsigned char* FILE_loadsize(const char* name, int* size, int flags);


/**
 * Reads one file into the output, line by line, starting with a "# 1 "file"" tag line.
 *
 * @param path  directory of the file, also used for its includes
 * @param fn  file name within @p path
 */
void cInputPreProcessor::readFile(int path, int fn)
{
    char name[160];
    tInputSource st;
    sprintf(name, "%s%s", path, fn);
    unsigned char* fileData = FILE_loadsize(name, &st.DataLen, 0);
    (*(unsigned char**)&st.ReadPtr) = (*(unsigned char**)&st.Data) = fileData;
    st.LineNumber = 1;
    readChar(&st);
    // PORT: the unit declares cInputPreProcessor::writeTagLine's third parameter as int; it receives a char*.
    writeTagLine(st.LineNumber, name);
    while (copyLine(&st, path, fn)) {
    }
    if (st.Data) {
        cMemMan_free(((unsigned char*)st.Data));
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", copyLine__18cInputPreProcessorR12tInputSourcePCcT2);
#ifdef SKIP_ASM
extern "C" void writeChar__18cInputPreProcessorc(cInputPreProcessor* self, char c);
extern "C" void readCmdLine__18cInputPreProcessorR12tInputSourcePCcT2(cInputPreProcessor* self, tInputSource* s,
    int a2, int a3);
extern "C" void skipCComment__18cInputPreProcessorR12tInputSourcePCcT2(cInputPreProcessor* self, tInputSource* s,
    int a2, int a3);
extern "C" void skipCppComment__18cInputPreProcessorR12tInputSourcePCcT2(cInputPreProcessor* self, tInputSource* s,
    int a2, int a3);

static inline int isWS_326150(int c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

/**
 * Copies one line of the source to the output, handling a "#" directive or a comment at the line start.
 *
 * Leading blanks are copied; line and block comments are passed to cInputPreProcessor::skipCppComment() and cInputPreProcessor::skipCComment().
 *
 * @param isrc  the input source (On Tour tInputSource&)
 * @param path  directory of the file, for includes and messages
 * @param fn  file name, for messages
 * @return true while the source has more characters
 */
bool cInputPreProcessor::copyLine(tInputSource* isrc, int path, int fn)
{
    int ch;
    for (;;) {
        ch = CurrentChar;
        if (!isWS_326150(ch))
            break;
        writeChar((char)CurrentChar);
        readChar(isrc);
        if (CurrentChar < 0)
            return false;
    }
    if (ch == '#') {
        readChar(isrc);
        readCmdLine(isrc, path, fn);
        return CurrentChar >= 0;
    }
    if (ch == '/') {
        readChar(isrc);
        int nextChar = CurrentChar;
        if (nextChar == '/') {
            skipCppComment(isrc, path, fn);
            return CurrentChar >= 0;
        }
        if (nextChar == '*') {
            readChar(isrc);
            skipCComment(isrc, path, fn);
            return CurrentChar >= 0;
        }
        writeChar('/');
    }
    while (CurrentChar >= 0) {
        writeChar((char)CurrentChar);
        if (CurrentChar == '\n') {
            isrc->LineNumber += 1;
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
/**
 * Writes a null-terminated string to the preprocessor output, one cInputPreProcessor::writeChar() per character.
 *
 * @param str  the string to write
 */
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
/**
 * Appends a character to the output buffer, growing it by 1 KB or half its size, whichever is larger.
 *
 * @param ch  the character
 */
void cInputPreProcessor::writeChar(char ch)
{
    cInputPreProcessor* outBuf = this;
    if (outBuf->OutputTop == outBuf->OutputLen) {
        int newCap = outBuf->OutputTop + 0x400;
        int grow = outBuf->OutputTop * 3 / 2;
        if (newCap < grow) {
            newCap = grow;
        }
        char* newData = (char*)operator_new_tag(newCap, "PreProcBuf", 0, 0);
        func_0041605C(newData, outBuf->OutputBuf, outBuf->OutputLen);
        if (outBuf->OutputBuf) {
            cMemMan_free(outBuf->OutputBuf);
        }
        outBuf->OutputBuf = newData;
        outBuf->OutputLen = newCap;
    }
    outBuf->OutputBuf[outBuf->OutputTop++] = ch;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("input/inputparse", writeTagLine__18cInputPreProcessoriPCc);
#ifdef SKIP_ASM
/**
 * Writes a "# <line> "<name>"" tag line so the parser can report the right file and line.
 *
 * @param line  line number in the source
 * @param name  file name (passed as an int in this unit)
 */
void cInputPreProcessor::writeTagLine(int line, const char* name)
{
    char buf[176];
    sprintf(buf, "# %d \"%s\"\n", line, name);
    writeString(buf);
}
#endif

//100%
INCLUDE_ASM("input/inputparse", readChar__18cInputPreProcessorR12tInputSource);
#ifdef SKIP_ASM
/**
 * Reads the source's next byte into the preprocessor's current character, or -1 at the end.
 *
 * @param isrc  the input source (On Tour tInputSource&)
 */
void cInputPreProcessor::readChar(tInputSource* isrc)
{
    if (isrc->ReadPtr == isrc->Data + isrc->DataLen) {
        CurrentChar = -1;
    } else {
        CurrentChar = *isrc->ReadPtr++;
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", skipCComment__18cInputPreProcessorR12tInputSourcePCcT2);
#ifdef SKIP_ASM
// PORT: cInputPreProcessor::error is called with (self, s, a2, a3, msg) here; bind the 5-arg form to that symbol.
void cInputPreProcessor_error_5(void* self, tInputSource* s, int a2, int a3, const char* msg)
    __asm__("error__18cInputPreProcessorR12tInputSourcePCcN22");
extern char str_unexpected_EOF_in_comment[];

/**
 * Skips a block comment, keeping its line breaks so line numbers stay right.
 *
 * Reads characters (the current one is at +0xC) until the closing star-slash: each newline inside counts a line on
 * @p isrc (+0xC) and is written out, and a comment without newlines is replaced by one space. When the input ends first
 * it calls the error reporter cInputPreProcessor::error with "unexpected EOF in comment"; that function is an empty stub in retail,
 * so nothing is reported.
 *
 * @param isrc      the input source (On Tour tInputSource); its line counter (+0xC) is advanced
 * @param path      directory of the file, for the error message
 * @param fileName  file name, for the error message
 */
// Skips a /* */ comment; newlines inside it are kept, otherwise it becomes one space.
void cInputPreProcessor::skipCComment(tInputSource* isrc, int path, int fileName)
{
    int single = 1;
    int run = 1;
    while (run) {
        int ch = CurrentChar;
        if (ch == '\n') {
            single = 0;
            isrc->LineNumber += 1;
            writeChar((char)CurrentChar);
        } else if (ch == '*') {
            readChar(isrc);
            if (CurrentChar != '/')
                continue;
            readChar(isrc);
            if (single) {
                writeChar(' ');
            }
            return;
        } else if (ch < 0) {
            goto error;
        }
        readChar(isrc);
    }
error:
    cInputPreProcessor_error_5(this, isrc, path, fileName, str_unexpected_EOF_in_comment);
}
#endif

//100%
INCLUDE_ASM("input/inputparse", skipCppComment__18cInputPreProcessorR12tInputSourcePCcT2);
#ifdef SKIP_ASM
/**
 * Skips a line comment up to the end of the line.
 *
 * Reads characters until a newline, which is counted on @p isrc, written out and consumed; reports "unexpected EOF in
 * comment" through cInputPreProcessor::error when the input ends first.
 *
 * @param isrc   the input source (On Tour tInputSource)
 * @param path  the file path, for the error message
 * @param fileName  the file name, for the error message
 */
void cInputPreProcessor::skipCppComment(tInputSource* isrc, int path, int fileName)
{
    for (;;) {
        int ch = CurrentChar;
        if (ch == '\n') {
            isrc->LineNumber += 1;
            writeChar((char)CurrentChar);
            readChar(isrc);
            return;
        }
        if (ch < 0) {
            goto error;
        }
        readChar(isrc);
    }
error:
    cInputPreProcessor_error_5(this, isrc, path, fileName, str_unexpected_EOF_in_comment);
}
#endif

//100%
INCLUDE_ASM("input/inputparse", skipToEOL__18cInputPreProcessorR12tInputSource);
#ifdef SKIP_ASM
/**
 * Skips the rest of the current line, including its newline, and counts the line.
 *
 * @param isrc  the input source (On Tour tInputSource&)
 */
void cInputPreProcessor::skipToEOL(tInputSource* isrc)
{
    while (CurrentChar >= 0) {
        readChar(isrc);
        if (CurrentChar == '\n') {
            readChar(isrc);
            isrc->LineNumber += 1;
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", readCmdLine__18cInputPreProcessorR12tInputSourcePCcT2);
#ifdef SKIP_ASM
static inline int isWS_3266E8(int c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

static inline int isAlpha_3266E8(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/**
 * Handles a "#" directive: only #include "file", which reads the file (relative to @p path) and writes a tag
 * line back.
 *
 * Any other directive or a malformed include is reported and the line skipped. The included name is copied
 * into
 * a 160-byte buffer without a length check.
 *
 * @param isrc  the input source (On Tour tInputSource&)
 * @param path  directory of the current file
 * @param fn  name of the current file
 */
void cInputPreProcessor::readCmdLine(tInputSource* isrc, int path, int fn)
{
    char word[16];
    char name[160];
    char buf[160];
    int ch;
    while (isWS_3266E8(ch = CurrentChar))
        readChar(isrc);
    if (ch <= 0) {
        cInputPreProcessor_error_5(this, isrc, path, fn, "unexpected EOF in pre-processor command");
        return;
    }
    char* wordPtr = word;
    do {
        if (!isAlpha_3266E8(CurrentChar))
            break;
        *wordPtr = CurrentChar;
        readChar(isrc);
        wordPtr++;
    } while (wordPtr - word < 15);
    *wordPtr = 0;
    if (strcmp(word, "include") == 0) {
        while (isWS_3266E8(ch = CurrentChar))
            readChar(isrc);
        if (ch != '"') {
            cInputPreProcessor_error_5(this, isrc, path, fn, "illegal 'include' directive");
            skipToEOL(isrc);
            return;
        }
        readChar(isrc);
        int n = 0;
        while (CurrentChar != '"') {
            int nameChar = CurrentChar;
            if (nameChar < 0 || nameChar == '\n') {
                cInputPreProcessor_error_5(this, isrc, path, fn, "illegal 'include' directive");
                skipToEOL(isrc);
                return;
            }
            name[n++] = CurrentChar;
            readChar(isrc);
        }
        name[n] = 0;
        readChar(isrc);
        while (isWS_3266E8(ch = CurrentChar))
            readChar(isrc);
        if (ch >= 0 && ch != '\n') {
            cInputPreProcessor_error_5(this, isrc, path, fn, "illegal 'include' directive");
            skipToEOL(isrc);
            return;
        }
        if (ch == '\n')
            isrc->LineNumber += 1;
        // PORT: the unit declares readFile__18cInputPreProcessorPCcT1's third parameter as int; it receives a char*.
        readFile(path, (int)name);
        sprintf(buf, "%s%s", path, fn);
        writeTagLine(isrc->LineNumber, buf);
        readChar(isrc);
    } else {
        cInputPreProcessor_error_5(this, isrc, path, fn, "illegal pre-processor directive");
        skipToEOL(isrc);
    }
}
#endif

//100%
INCLUDE_ASM("input/inputparse", error__18cInputPreProcessorR12tInputSourcePCcN22);
#ifdef SKIP_ASM
/**
 * Does nothing: the input preprocessor's error report, compiled out of this build.
 *
 * cInputPreProcessor::skipCComment, cInputPreProcessor::skipCppComment and cInputPreProcessor::readCmdLine call it with
 * the input source, path, file name and a message such as "unexpected EOF in comment"; the arguments are ignored.
 */
void cInputPreProcessor::error()
{
}
#endif
