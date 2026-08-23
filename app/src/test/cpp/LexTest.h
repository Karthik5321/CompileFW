#pragma once
#include <cassert>
#include <iostream>
#include "core/Lex/Lex.h"
#include "framework/test.hpp"

void assertToken(const Token& token, const std::string& expectedType, const std::string& expectedValue) {
    if (token.type.name != expectedType || token.value != expectedValue) {
        std::cerr << "FAIL: expected [" << expectedType << " = '" << expectedValue
                  << "'] but got [" << token.type.name << " = '" << token.value << "']" << std::endl;
        assert(false);
    }
}

TEST(1, "test_var_assignment", "10 var A = 5 tokenizes to INTEGER VAR IDENTIFIER ASSIGN INTEGER") {
    Lex lex;
    auto tokens = lex.tokenize("10 var A = 5");
    EQUAL(tokens.size(), 5);
    assertToken(tokens[0], "INTEGER",    "10");
    assertToken(tokens[1], "VAR",        "var");
    assertToken(tokens[2], "IDENTIFIER", "A");
    assertToken(tokens[3], "ASSIGN",     "=");
    assertToken(tokens[4], "INTEGER",    "5");
}

TEST(2, "test_keywords", "keyword tokens tokenize to their respective types") {
    Lex lex;
    auto tokens = lex.tokenize("print if else while for break continue return function");
    EQUAL(tokens.size(), 9);
    assertToken(tokens[0], "PRINT",    "print");
    assertToken(tokens[1], "IF",       "if");
    assertToken(tokens[2], "ELSE",     "else");
    assertToken(tokens[3], "WHILE",    "while");
    assertToken(tokens[4], "FOR",      "for");
    assertToken(tokens[5], "BREAK",    "break");
    assertToken(tokens[6], "CONTINUE", "continue");
    assertToken(tokens[7], "RETURN",   "return");
    assertToken(tokens[8], "FUNCTION", "function");
}

TEST(3, "test_arithmetic_operators", "a+b-c*d/e%f tokenizes into identifiers and arithmetic operators") {
    Lex lex;
    auto tokens = lex.tokenize("a+b-c*d/e%f");
    EQUAL(tokens.size(), 11);
    assertToken(tokens[0], "IDENTIFIER", "a");
    assertToken(tokens[1], "PLUS",       "+");
    assertToken(tokens[2], "IDENTIFIER", "b");
    assertToken(tokens[3], "MINUS",      "-");
    assertToken(tokens[4], "IDENTIFIER", "c");
    assertToken(tokens[5], "MUL",        "*");
    assertToken(tokens[6], "IDENTIFIER", "d");
    assertToken(tokens[7], "DIV",        "/");
    assertToken(tokens[8], "IDENTIFIER", "e");
    assertToken(tokens[9], "MOD",        "%");
    assertToken(tokens[10], "IDENTIFIER","f");
}

TEST(4, "test_comparison_operators", "==!=>=<=>< tokenizes into the six comparison operators") {
    Lex lex;
    auto tokens = lex.tokenize("==!=>=<=><");
    EQUAL(tokens.size(), 6);
    assertToken(tokens[0], "EQUAL",         "==");
    assertToken(tokens[1], "NOT_EQUAL",     "!=");
    assertToken(tokens[2], "GREATER_EQUAL", ">=");
    assertToken(tokens[3], "LESS_EQUAL",    "<=");
    assertToken(tokens[4], "GREATER",       ">");
    assertToken(tokens[5], "LESS",          "<");
}

TEST(5, "test_logical_operators", "&&||! tokenizes into AND OR NOT") {
    Lex lex;
    auto tokens = lex.tokenize("&&||!");
    EQUAL(tokens.size(), 3);
    assertToken(tokens[0], "AND", "&&");
    assertToken(tokens[1], "OR",  "||");
    assertToken(tokens[2], "NOT", "!");
}

TEST(6, "test_string_literal", "a quoted string tokenizes to a single STRING_LITERAL token") {
    Lex lex;
    auto tokens = lex.tokenize("\"hello world\"");
    EQUAL(tokens.size(), 1);
    assertToken(tokens[0], "STRING_LITERAL", "\"hello world\"");
}

TEST(7, "test_float_number", "3.14 tokenizes to a single FLOAT_NUMBER token") {
    Lex lex;
    auto tokens = lex.tokenize("3.14");
    EQUAL(tokens.size(), 1);
    assertToken(tokens[0], "FLOAT_NUMBER", "3.14");
}

TEST(8, "test_integer", "42 tokenizes to a single INTEGER token") {
    Lex lex;
    auto tokens = lex.tokenize("42");
    EQUAL(tokens.size(), 1);
    assertToken(tokens[0], "INTEGER", "42");
}

TEST(9, "test_identifier", "myVar_2 tokenizes to a single IDENTIFIER token") {
    Lex lex;
    auto tokens = lex.tokenize("myVar_2");
    EQUAL(tokens.size(), 1);
    assertToken(tokens[0], "IDENTIFIER", "myVar_2");
}

TEST(10, "test_braces_and_parens", "(){}[] tokenizes into the six bracket tokens") {
    Lex lex;
    auto tokens = lex.tokenize("(){}[]");
    EQUAL(tokens.size(), 6);
    assertToken(tokens[0], "LPAREN",   "(");
    assertToken(tokens[1], "RPAREN",   ")");
    assertToken(tokens[2], "LBRACE",   "{");
    assertToken(tokens[3], "RBRACE",   "}");
    assertToken(tokens[4], "LBRACKET", "[");
    assertToken(tokens[5], "RBRACKET", "]");
}

TEST(11, "test_print_statement", "print(\"hi\") tokenizes into PRINT LPAREN STRING_LITERAL RPAREN") {
    Lex lex;
    auto tokens = lex.tokenize("print(\"hi\")");
    EQUAL(tokens.size(), 4);
    assertToken(tokens[0], "PRINT",          "print");
    assertToken(tokens[1], "LPAREN",         "(");
    assertToken(tokens[2], "STRING_LITERAL", "\"hi\"");
    assertToken(tokens[3], "RPAREN",         ")");
}

TEST(12, "test_spaces_are_skipped", "whitespace between identifiers is not tokenized") {
    Lex lex;
    auto tokens = lex.tokenize("a   b");
    EQUAL(tokens.size(), 2);
    assertToken(tokens[0], "IDENTIFIER", "a");
    assertToken(tokens[1], "IDENTIFIER", "b");
}

TEST(13, "test_type_keywords", "int float string bool true false null tokenize to their respective types") {
    Lex lex;
    auto tokens = lex.tokenize("int float string bool true false null");
    EQUAL(tokens.size(), 7);
    assertToken(tokens[0], "INT",    "int");
    assertToken(tokens[1], "FLOAT",  "float");
    assertToken(tokens[2], "STRING", "string");
    assertToken(tokens[3], "BOOL",   "bool");
    assertToken(tokens[4], "TRUE",   "true");
    assertToken(tokens[5], "FALSE",  "false");
    assertToken(tokens[6], "NULL",   "null");
}

TEST(14, "test_inline_comment_skipped", "a line consisting only of a // comment tokenizes to nothing") {
    Lex lex;
    auto tokens = lex.tokenize("// this is a comment");
    EQUAL(tokens.size(), 0);
}

TEST(15, "test_inline_comment_after_code", "a // comment after code is stripped, leaving only the code tokens") {
    Lex lex;
    auto tokens = lex.tokenize("a = 1// comment");
    EQUAL(tokens.size(), 3);
    assertToken(tokens[0], "IDENTIFIER", "a");
    assertToken(tokens[1], "ASSIGN",     "=");
    assertToken(tokens[2], "INTEGER",    "1");
}

TEST(16, "test_block_comment_skipped", "a /* ... */ block comment on its own tokenizes to nothing") {
    Lex lex;
    auto tokens = lex.tokenize("/* block comment */");
    EQUAL(tokens.size(), 0);
}

TEST(17, "test_block_comment_between_code", "a /* ... */ block comment between identifiers is stripped") {
    Lex lex;
    auto tokens = lex.tokenize("a/* comment */b");
    EQUAL(tokens.size(), 2);
    assertToken(tokens[0], "IDENTIFIER", "a");
    assertToken(tokens[1], "IDENTIFIER", "b");
}

TEST(18, "test_function_definition", "function add(a, b) { return a + b } tokenizes into the full 13-token sequence") {
    Lex lex;
    auto tokens = lex.tokenize("function add(a, b) { return a + b }");
    EQUAL(tokens.size(), 13);
    assertToken(tokens[0],  "FUNCTION",   "function");
    assertToken(tokens[1],  "IDENTIFIER", "add");
    assertToken(tokens[2],  "LPAREN",     "(");
    assertToken(tokens[3],  "IDENTIFIER", "a");
    assertToken(tokens[4],  "COMMA",      ",");
    assertToken(tokens[5],  "IDENTIFIER", "b");
    assertToken(tokens[6],  "RPAREN",     ")");
    assertToken(tokens[7],  "LBRACE",     "{");
    assertToken(tokens[8],  "RETURN",     "return");
    assertToken(tokens[9],  "IDENTIFIER", "a");
    assertToken(tokens[10], "PLUS",       "+");
    assertToken(tokens[11], "IDENTIFIER", "b");
    assertToken(tokens[12], "RBRACE",     "}");
}
