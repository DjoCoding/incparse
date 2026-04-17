#include <assert.h>
#include <stdio.h>
#include <ctype.h>

#define STRING_VIEW_IMPLEMENTATION
#include <sv.h>

#include <array.h>

#define __int__min(a, b) ((a) < (b) ? (a) : (b))
#define __int__max(a, b) ((a) < (b) ? (a) : (b))

char error[1024] = {0};
size_t len = 0;

static inline void clearerror() {
    len = 0;
    memset(error, 0, 1024);
}

static inline bool haserror() {
    return len > 0;
}

static inline char *geterror() {
    return error;
}

typedef double number;

typedef enum {
    TOK_KIND_INVALID = 0,
    TOK_KIND_LITERAL,
    TOK_KIND_OPERATOR
} TokenKind;

typedef enum {
    OP_INVALID = 0,
    OP_ADD,
    OP_SUB,
    OP_MULT,
    OP_DIV,
} Operator;

typedef struct {
    TokenKind       kind;
    size_t          offset;
    union {
        number      num;
        Operator    op;
    } as;
} Token;

typedef struct {
    Token       *items;
    size_t      len;
    size_t      size;
} TokenList;

static inline char *token_kind_to_string(TokenKind kind) {
    if(kind == TOK_KIND_INVALID) return "invalid";
    if(kind == TOK_KIND_LITERAL) return "literal";
    if(kind == TOK_KIND_OPERATOR) return "operator";
    assert(false && "unreachable");
} 

TokenList lex(StringView content) {
    TokenList tokens = {0};

    size_t current = 0;
    while(current < content.len) {
        char c = content.data[current];
        
        if(isspace(c)) {
            current += 1;
            continue;
        }

        if(c == '+') {
            Token token = (Token){.kind=TOK_KIND_OPERATOR,.offset=current,.as.op=OP_ADD};
            arrappend(tokens, token);
            current += 1;
            continue;
        }

        if(c == '-') {
            Token token = (Token){.kind=TOK_KIND_OPERATOR,.offset=current,.as.op=OP_SUB};
            arrappend(tokens, token);
            current += 1;
            continue;
        }

        if(c == '/') {
            Token token = (Token){.kind=TOK_KIND_OPERATOR,.offset=current,.as.op=OP_DIV};
            arrappend(tokens, token);
            current += 1;
            continue;
        }

        if(c == '*') {
            Token token = (Token){.kind=TOK_KIND_OPERATOR,.offset=current,.as.op=OP_MULT};
            arrappend(tokens, token);
            current += 1;
            continue;
        }

        if(isdigit(c)) {
            size_t offset = current;

            number value = 0;
            while(current < content.len) {
                if(!isdigit(content.data[current])) break;
                value *= 10;
                value += content.data[current] - '0';
                current += 1;
            }

            Token token = (Token){.kind=TOK_KIND_LITERAL,.offset=offset,.as.num=value};
            arrappend(tokens, token);
            continue;
        }

 
        clearerror();
        len = sprintf(error, "invalid char %c", c);
        break;
    }

    if(haserror()) {
        if(tokens.size != 0) free(tokens.items);
        return (TokenList){0};
    }

    return tokens;
}

typedef enum {
    EXPR_KIND_BINARY,
    EXPR_KIND_LITERAL,
} ExpressionKind;

typedef struct Expression Expression;

struct Expression {
    ExpressionKind      kind;
    size_t              start;
    size_t              end;
    union {
        struct {
            Expression *left;
            Expression *right;
            Operator    op;
        } binary;
        union {
            number      num;
        } literal;
    } as;
};

Expression *expr_new() {
    Expression *expr = malloc(sizeof(*expr));
    assert(expr != NULL);
    return expr;
}

void expr_free(Expression *expr) {
    if(expr->kind == EXPR_KIND_BINARY) {
        expr_free(expr->as.binary.left);
        expr_free(expr->as.binary.right);
    }
    free(expr);
}

Expression *__int__parse_literal(TokenList tokens, size_t *current) {
    size_t start = *current;

    Token token = tokens.items[*current];
    if(token.kind != TOK_KIND_LITERAL) {
        clearerror();
        len = sprintf(error, "expected literal, found other");
        return NULL;        
    }

    Expression *expr = expr_new();
    expr->kind = EXPR_KIND_LITERAL;
    expr->as.literal.num = token.as.num;

    *current += 1;
    size_t end = *current;

    expr->start = start;
    expr->end   = end;

    return expr;
}

Expression *__int__parse_binary(TokenList tokens, size_t *current, size_t end) {
    size_t start = *current;

    Expression *left = __int__parse_literal(tokens, current);
    if(left == NULL) return NULL;
    
    while(*current < end) {
        Token token = tokens.items[*current];
        if(token.kind != TOK_KIND_OPERATOR) {
            clearerror();
            len = sprintf(error, "expected operator, but found else");
            expr_free(left);
            return NULL;
        }

        *current += 1;

        Expression *right = __int__parse_literal(tokens, current);
        if(right == NULL) {
            expr_free(left);
            return NULL;
        }

        size_t end = *current;

        Expression *bin = expr_new();
        bin->kind = EXPR_KIND_BINARY;
        bin->as.binary.left = left;
        bin->as.binary.right = right;
        bin->as.binary.op = token.as.op;

        bin->start = start;
        bin->end   = end;

        left = bin;
    }

    return left;
}

Expression *parse(TokenList tokens, size_t start, size_t end) {
    if(start >= tokens.len) return NULL;
    if(start >= end)        return NULL;
    size_t current = start;
    return __int__parse_binary(tokens, &current, end);
}

bool token_equal(Token a, Token b) {
    if(a.kind != b.kind) return false;
    if(a.kind == TOK_KIND_LITERAL) return (a.as.num == b.as.num);
    if(a.kind == TOK_KIND_OPERATOR) return (a.as.op == b.as.op);
    return false;
}

void tokens_diff(TokenList old, TokenList new, size_t *start, size_t *end) {
    size_t i = 0;
    while(i < __int__min(old.len, new.len)) {
        if(!token_equal(old.items[i], new.items[i])) break;
        i += 1;
    }
    *start = i;

    if(old.len < new.len) {
        *end = new.len;
        return;
    } 
    
    if(old.len > new.len) {
        *end = old.len;
    } 
    
    i = old.len;
    while(i > 0) {
        if(!token_equal(old.items[i], new.items[i])) break;
        i -= 1;
    }

    *end = i;
}

void tokens_find_safe_boundaries(TokenList tokens, size_t *start, size_t *end) {
    while(*start > 0 && tokens.items[*start].kind != TOK_KIND_LITERAL) {
        *start -= 1;
    }

    while(*end < tokens.len && tokens.items[*end - 1].kind != TOK_KIND_LITERAL) {
        end += 1;
    }
}

Expression *expr_find_range_and_replace(Expression *old, Expression *new_part, size_t start, size_t end) {
    if(old == NULL) return new_part;

    if(old->start < start) {
        if(old->kind == EXPR_KIND_BINARY) {
            old->as.binary.right = expr_find_range_and_replace(old->as.binary.right, new_part, start, end);
            return old;
        }
        return old;
    }

    if(old->end > end) {
        if(old->kind == EXPR_KIND_BINARY) {
            old->as.binary.left = expr_find_range_and_replace(old->as.binary.left, new_part, start, end);
            return old;
        }
        return old;
    }

    expr_free(old);
    return new_part;
}

void expr_dump(Expression *expr) {
    if(expr->kind == EXPR_KIND_BINARY) {
        expr_dump(expr->as.binary.left);
        if(expr->as.binary.op == OP_ADD) printf("+");
        else if(expr->as.binary.op == OP_SUB) printf("-");
        else if(expr->as.binary.op == OP_MULT) printf("*");
        else if(expr->as.binary.op == OP_DIV) printf("/");
        return expr_dump(expr->as.binary.right);
    }

    if(expr->kind == EXPR_KIND_LITERAL) {
        printf("%.2f", expr->as.literal.num);
        return;
    }

    assert(false);
}

number expr_eval(Expression *expr) {
    if(expr->kind == EXPR_KIND_LITERAL) return expr->as.literal.num;
    if(expr->kind == EXPR_KIND_BINARY) {
        number left = expr_eval(expr->as.binary.left);
        number right = expr_eval(expr->as.binary.right);
        if(expr->as.binary.op == OP_ADD)   return left + right;
        if(expr->as.binary.op == OP_SUB)   return left - right;
        if(expr->as.binary.op == OP_MULT)  return left * right;
        if(expr->as.binary.op == OP_DIV)   return left / right;
        assert(false);
    }
    assert(false);
}
