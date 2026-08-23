#pragma once
#include "TokenDef.h"
#include<vector>
const TokenDef INLINE_COMMENT = TokenDef("INLINE_COMMENT", "//", "//.*\n", 0, true);
const TokenDef BLOCK_COMMENT = TokenDef("BLOCK_COMMENT", "/*", "/\\*.*?\\*/", 0, true);
const TokenDef PRINT = TokenDef("PRINT","print",1);
const TokenDef INPUT = TokenDef("INPUT","input",1);
const TokenDef IF = TokenDef("IF","if",1);
const TokenDef ELSE = TokenDef("ELSE","else",1);
const TokenDef WHILE = TokenDef("WHILE","while",1);
const TokenDef FOR = TokenDef("FOR","for",1);
const TokenDef BREAK = TokenDef("BREAK","break",1);
const TokenDef CONTINUE = TokenDef("CONTINUE","continue",1);
const TokenDef RETURN = TokenDef("RETURN","return",1);
const TokenDef VAR = TokenDef("VAR","var",1);
const TokenDef FUNCTION = TokenDef("FUNCTION","function",1);
const TokenDef TRUE_KW = TokenDef("TRUE","true",1);
const TokenDef FALSE_KW = TokenDef("FALSE","false",1);
const TokenDef NULLPOINTER = TokenDef("NULL","null",1);
const TokenDef INT = TokenDef("INT","int",1);
const TokenDef FLOAT = TokenDef("FLOAT","float",1);
const TokenDef STRING = TokenDef("STRING","string",1);
const TokenDef BOOL = TokenDef("BOOL","bool",1);
const TokenDef PLUS = TokenDef("PLUS","\\+",1);
const TokenDef MINUS = TokenDef("MINUS","\\-",1);
const TokenDef MUL = TokenDef("MUL","\\*",1);
const TokenDef DIV = TokenDef("DIV","\\/",1);
const TokenDef MOD = TokenDef("MOD","%",1);
const TokenDef EQUAL = TokenDef("EQUAL","==",1);
const TokenDef NOT_EQUAL = TokenDef("NOT_EQUAL","!=",1);
const TokenDef GREATER = TokenDef("GREATER",">",1);
const TokenDef LESS = TokenDef("LESS","<",1);
const TokenDef GREATER_EQUAL = TokenDef("GREATER_EQUAL",">=",1);
const TokenDef LESS_EQUAL = TokenDef("LESS_EQUAL","<=",1);
const TokenDef AND = TokenDef("AND","&&",1);
const TokenDef OR = TokenDef("OR","\\|\\|",1);
const TokenDef NOT = TokenDef("NOT","!",1);
const TokenDef ASSIGN = TokenDef("ASSIGN","=",1);
const TokenDef COMMA = TokenDef("COMMA",",",1);
const TokenDef SEMICOLON = TokenDef("SEMICOLON",";",1);
const TokenDef LPAREN = TokenDef("LPAREN","\\(",1);
const TokenDef RPAREN = TokenDef("RPAREN","\\)",1);
const TokenDef LBRACE = TokenDef("LBRACE","\\{",1);
const TokenDef RBRACE = TokenDef("RBRACE","\\}",1);
const TokenDef LBRACKET = TokenDef("LBRACKET","\\[",1);
const TokenDef RBRACKET = TokenDef("RBRACKET","\\]",1);
const TokenDef DOT = TokenDef("DOT","\\.",1);
const TokenDef COLON = TokenDef("COLON",":",2);
const TokenDef SPACE = TokenDef("SPACE"," ",1,true);
const TokenDef TAB = TokenDef("TAB","\t",1,true);
const TokenDef NEWLINE = TokenDef("NEWLINE","\n",1,true);
const TokenDef STRING_LITERAL = TokenDef("STRING_LITERAL","\"[^\"]*\"",2);
const TokenDef IDENTIFIER = TokenDef("IDENTIFIER","[a-zA-Z_][a-zA-Z0-9_]*",2);
const TokenDef INTEGER = TokenDef("INTEGER","[0-9]+",2);
const TokenDef FLOAT_NUMBER = TokenDef("FLOAT_NUMBER","[0-9]+\\.[0-9]*",2);
const std::vector<TokenDef> tokens = {
	INLINE_COMMENT, BLOCK_COMMENT,
	PRINT, INPUT, IF, ELSE, WHILE, FOR, BREAK, CONTINUE, RETURN, VAR,
	FUNCTION, TRUE_KW, FALSE_KW, NULLPOINTER, INT, FLOAT, STRING, BOOL,
	PLUS, MINUS, MUL, DIV, MOD, EQUAL, NOT_EQUAL, GREATER, LESS,
	GREATER_EQUAL, LESS_EQUAL, AND, OR, NOT, ASSIGN, COMMA, SEMICOLON,
	LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET, DOT, COLON,
	SPACE, TAB, NEWLINE, STRING_LITERAL, IDENTIFIER, FLOAT_NUMBER, INTEGER
};
