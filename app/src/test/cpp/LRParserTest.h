#pragma once
#include <cassert>
#include <iostream>
#include <vector>
#include "core/Grammar/Grammar.h"
#include "core/Context/Context.h"
#include "core/Parser/BottomUp/LR.h"
#include "core/Parser/BottomUp/CLR/CLR.h"
#include "core/Parser/BottomUp/LALR/LALR.h"
#include "framework/test.hpp"
#include "GrammarTest.h"

// ── prerequisites ────────────────────────────────────────────────────────────
// CLR::parse (CLR.h) and LALR::parse (LALR.h) are still declared with no
// body anywhere in the repo. Each is its class's key function, so merely
// constructing a CLR or LALR object (regardless of whether .parse() is ever
// called) needs it resolved, or the link fails with "undefined reference to
// vtable for CLR/LALR". Plain LR is unaffected (SHIFT/REDUCE/ACCEPT/Action
// are now all self-contained). LALR additionally needs Action::process /
// Action::getType (Action.h - still declared, no body, not `= 0`) resolved,
// since handleRepetativeState() does `dynamic_cast<SHIFT*>`, which needs
// Action's typeinfo. The guard-clause tests in Group 0, and every
// plain-LR-class test below, don't touch any of this and build/run today.
//
// None of these tests call LR::parse()/CLR::parse()/LALR::parse() to drive
// tokens - driveLR() below walks parseTable/states/columns directly with a
// textbook-correct LR driving loop instead, so these tests isolate whether
// generateParseTable() built a correct table from whether parse()'s own
// driving loop is correct - two different, separately-changing questions.

// ── grammar/token helpers ────────────────────────────────────────────────────

// Token->Grammar resolution (getGrammarForTokenDef in Grammar.h) matches by
// TokenDef::operator== against each grammar's own .tokenDef, so reusing that
// exact TokenDef trivially satisfies it.
Token mkLRToken(Grammar* g) {
    return Token(g->tokenDef, g->name);
}
void printParseTable(Context context,LR* lr)
{
    for(int i =0; i < lr->columns.size();i++)
    {
        std::cout << "Column " << i << ": " << lr->columns[i]->name << std::endl;
    }
    for(int i = 0;i < lr->states.size();i++)
    {
       std::cout << "State " << i << ": " << lr->states[i] << std::endl;
    }
    for(int i = 0;i < lr->parseTable.size();i++)
    {
        std::cout << "State " << i << ": " << std::endl;
        for(int j = 0;j < lr->parseTable[i].size();j++)
        {
            Action* action = lr->parseTable[i][j];
            if(action == nullptr)
            {
                std::cout << "  Column " << j << ": nullptr" << std::endl;
            }
            else
            {
                std::cout << "  Column " << j << ": ";
                if(action->getType() == ActionType::SHIFT)
                {
                    SHIFT* shift = static_cast<SHIFT*>(action);
                    std::cout << "SHIFT to state " << shift->stateIndex << std::endl;
                }
                else if(action->getType() == ActionType::REDUCE)
                {
                    REDUCE* reduce = static_cast<REDUCE*>(action);
                    std::cout << "REDUCE by grammar " << reduce->grammar->name << ", rule index " << reduce->ruleIndex << std::endl;
                }
                else if(action->getType() == ActionType::ACCEPT)
                {
                    std::cout << "ACCEPT" << std::endl;
                }
            }
        }
    }
}
int findLRColumn(std::vector<Grammar*>& columns, Grammar* g) {
    for (std::size_t c = 0; c < columns.size(); c++) {
        if (*columns[c] == *g) return (int)c;
    }
    return -1;
}

enum class DriveResult { ACCEPTED, NO_ACTION, UNKNOWN_TOKEN, LOOP_GUARD };

// Textbook LR driver over an already-built table: shift/reduce/goto/accept,
// using only getType() + static_cast (never dynamic_cast/typeid, which would
// need Action's typeinfo - itself unresolved, see prerequisites above) and a
// private state stack (never touches parser.stack/Action::process).
DriveResult driveLR(LR& parser, const std::vector<Grammar*>& input) {
    std::vector<int> stateStack;
    stateStack.push_back(0);
    std::size_t pos = 0;
    for (int steps = 0; steps < 5000; steps++) {
        Grammar* lookahead = (pos < input.size()) ? input[pos] : &END_SYMBOL;
        int col = findLRColumn(parser.columns, lookahead);
        if (col == -1) return DriveResult::UNKNOWN_TOKEN;
        if (stateStack.empty()) return DriveResult::NO_ACTION;
        int state = stateStack.back();
        if (state >= (int)parser.parseTable.size()) return DriveResult::NO_ACTION;
        Action* action = parser.parseTable[state][col];
        if (action == nullptr) return DriveResult::NO_ACTION;
        if (action->getType() == ActionType::ACCEPT) return DriveResult::ACCEPTED;
        if (action->getType() == ActionType::SHIFT) {
            SHIFT* sh = static_cast<SHIFT*>(action);
            stateStack.push_back(sh->stateIndex);
            pos++;
            continue;
        }
        REDUCE* rd = static_cast<REDUCE*>(action);
        const std::vector<Grammar*>& reducedRule = rd->grammar->rules[rd->ruleIndex];
        // An EPSILON production is stored as a 1-element rule ({&EPSILON}),
        // but it consumes zero real symbols, so it pops zero stack frames.
        bool isEpsilonRule = reducedRule.size() == 1 && reducedRule[0]->type == GrammarType::EPSILON;
        int ruleLen = isEpsilonRule ? 0 : (int)reducedRule.size();
        for (int i = 0; i < ruleLen; i++) {
            if (stateStack.empty()) return DriveResult::NO_ACTION;
            stateStack.pop_back();
        }
        if (stateStack.empty()) return DriveResult::NO_ACTION;
        int gotoCol = findLRColumn(parser.columns, rd->grammar);
        if (gotoCol == -1) return DriveResult::NO_ACTION;
        Action* gotoAction = parser.parseTable[stateStack.back()][gotoCol];
        if (gotoAction == nullptr || gotoAction->getType() != ActionType::SHIFT) {
            return DriveResult::NO_ACTION;
        }
        SHIFT* gotoShift = static_cast<SHIFT*>(gotoAction);
        stateStack.push_back(gotoShift->stateIndex);
    }
    return DriveResult::LOOP_GUARD;
}

// ══ Group 0: parse() guard clauses - build/run today, no stubs required ═════
// Driven entirely through LR's public members (parseTable/columns/stack/
// isAccepted) so no table generation or Action polymorphism is touched.

TEST(89, "test_parse_throws_when_table_empty", "parse() before generateParseTable() => 'Parse table is empty'") {
    LR parser;
    Grammar a = mkTerm("a");
    Token t = mkLRToken(&a);
    ASSERT_THROW(parser.parse(&t), std::runtime_error);
}

TEST(90, "test_parse_throws_when_token_grammar_null", "Token whose TokenDef matches nothing in columns => 'Token grammar is null'") {
    LR parser;
    parser.parseTable.push_back(std::vector<Action*>());
    Grammar a = mkTerm("a");
    Token t = mkLRToken(&a);
    ASSERT(parser.columns.empty());
    ASSERT_THROW(parser.parse(&t), std::runtime_error);
}

TEST(91, "test_parse_throws_when_state_index_out_of_bounds", "Stack top state index >= parseTable.size() => 'State index out of bounds'") {
    LR parser;
    Grammar a = mkTerm("a");
    parser.columns.push_back(&a);
    parser.parseTable.push_back(std::vector<Action*>(1, nullptr));
    parser.stack.stack.clear();
    parser.stack.push(StackValue(5));
    Token t = mkLRToken(&a);
    ASSERT_THROW(parser.parse(&t), std::runtime_error);
}

// getGrammarForTokenDef() now sources tokenGrammar directly from `columns`,
// so the later `columns` re-scan for it can never come up empty - the
// original "column not found" guard is unreachable through parse() as
// currently written. This exercises the other new guard instead: a status
// code from Action::process() outside {0,1}.
TEST(92, "test_parse_throws_on_invalid_action_status", "action->process() returning neither 0 (continue) nor 1 (accept) => 'Invalid action status'") {
    class BadStatusAction : public Action {
        public:
        ActionType getType() override { return ActionType::SHIFT; }
        int process(Stack<StackValue>*, std::vector<std::vector<Action*>>*, std::vector<Grammar*>*) override {
            return 2;
        }
    };
    LR parser;
    Grammar a = mkTerm("a");
    parser.columns.push_back(&a);
    parser.parseTable.push_back(std::vector<Action*>(1, new BadStatusAction()));
    Token t = mkLRToken(&a);
    ASSERT_THROW(parser.parse(&t), std::runtime_error);
}

TEST(93, "test_parse_throws_when_no_action_for_state_and_column", "Matching column but nullptr table entry => 'No action found for state and column'") {
    LR parser;
    Grammar a = mkTerm("a");
    parser.columns.push_back(&a);
    parser.parseTable.push_back(std::vector<Action*>(1, nullptr));
    Token t = mkLRToken(&a);
    ASSERT_THROW(parser.parse(&t), std::runtime_error);
}

TEST(94, "test_parse_throws_when_already_accepted", "parse() called again after isAccepted == true => 'Parsing has already been accepted'") {
    LR parser;
    Grammar a = mkTerm("a");
    parser.columns.push_back(&a);
    parser.parseTable.push_back(std::vector<Action*>(1, nullptr));
    parser.isAccepted = true;
    Token t = mkLRToken(&a);
    ASSERT_THROW(parser.parse(&t), std::runtime_error);
}

TEST(95, "test_parse_throws_when_stack_empty", "Empty state stack => 'Stack is empty'") {
    LR parser;
    Grammar a = mkTerm("a");
    parser.columns.push_back(&a);
    parser.parseTable.push_back(std::vector<Action*>(1, nullptr));
    parser.stack.stack.clear();
    Token t = mkLRToken(&a);
    ASSERT_THROW(parser.parse(&t), std::runtime_error);
}

// ══ Group 1: basic table generation + accept/reject (needs ACCEPT stub) ═════

// S -> a
TEST(96, "test_table_trivial_single_terminal_shift_reduce_accept", "S -> a  =>  table accepts \"a\"") {
    Grammar a = mkTerm("a");
    Grammar S = mkStartSym("S", {{&a}});
    Context context;
    context.setGrammars({&S, &a});
    context.setStartGrammar(&S);
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(context));
    ASSERT(driveLR(parser, {&a}) == DriveResult::ACCEPTED);
}

// S -> a b c
TEST(97, "test_table_concatenation_accepts_full_sequence", "S -> a b c  =>  table accepts \"abc\"") {
    Grammar a = mkTerm("a"), b = mkTerm("b"), c = mkTerm("c");
    Grammar S = mkStartSym("S", {{&a, &b, &c}});
    Context context;
    context.setGrammars({&S, &a, &b, &c});
    context.setStartGrammar(&S);
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(context));
    ASSERT(driveLR(parser, {&a, &b, &c}) == DriveResult::ACCEPTED);
}

TEST(98, "test_table_concatenation_rejects_incomplete_input", "S -> a b c  =>  \"ab\" then end-of-input is rejected") {
    Grammar a = mkTerm("a"), b = mkTerm("b"), c = mkTerm("c");
    Grammar S = mkStartSym("S", {{&a, &b, &c}});
    Context context;
    context.setGrammars({&S, &a, &b, &c});
    context.setStartGrammar(&S);
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(context));
    ASSERT(driveLR(parser, {&a, &b}) == DriveResult::NO_ACTION);
}

TEST(99, "test_table_concatenation_rejects_unknown_token_mid_sequence", "S -> a b c  =>  a foreign token mid-stream is rejected") {
    Grammar a = mkTerm("a"), b = mkTerm("b"), c = mkTerm("c");
    Grammar foreign = mkTerm("x");
    Grammar S = mkStartSym("S", {{&a, &b, &c}});
    Context context;
    context.setGrammars({&S, &a, &b, &c});
    context.setStartGrammar(&S);
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(context));
    ASSERT(driveLR(parser, {&a, &foreign, &c}) == DriveResult::UNKNOWN_TOKEN);
}

// S -> a | b
TEST(100, "test_table_alternation_accepts_either_branch", "S -> a | b  =>  table accepts both \"a\" and \"b\"") {
    Grammar a = mkTerm("a"), b = mkTerm("b");
    Grammar S = mkStartSym("S", {{&a}, {&b}});
    Context context;
    context.setGrammars({&S, &a, &b});
    context.setStartGrammar(&S);
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(context));
    ASSERT(driveLR(parser, {&a}) == DriveResult::ACCEPTED);
    ASSERT(driveLR(parser, {&b}) == DriveResult::ACCEPTED);
}

TEST(101, "test_table_alternation_rejects_unknown_start_token", "S -> a | b  =>  a token outside the grammar is rejected at state 0") {
    Grammar a = mkTerm("a"), b = mkTerm("b"), c = mkTerm("c");
    Grammar S = mkStartSym("S", {{&a}, {&b}});
    Context context;
    context.setGrammars({&S, &a, &b});
    context.setStartGrammar(&S);
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(context));
    ASSERT(driveLR(parser, {&c}) == DriveResult::UNKNOWN_TOKEN);
}

// S -> A B ; A -> a | EPSILON ; B -> b
TEST(102, "test_table_epsilon_nullable_nonterminal_accept_and_reject", "S -> A B, A -> a | EPSILON, B -> b  =>  accepts \"ab\" and \"b\" (nullable A)") {
    Grammar a = mkTerm("a"), b = mkTerm("b");
    Grammar A = mkNT("A", {{&a}, {&EPSILON}});
    Grammar B = mkNT("B", {{&b}});
    Grammar S = mkStartSym("S", {{&A, &B}});
    Context context;
    context.setGrammars({&S, &A, &B, &a, &b});
    context.setStartGrammar(&S);
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(context));
    for(int i = 0; i < parser.columns.size(); i++) {
        std::cout << "columns[" << i << "] = " << parser.columns[i]->name << std::endl;
    }
    for(int i = 0; i < parser.states.size(); i++) {
        std::cout << "states[" << i << "] = {";
        std::cout << parser.states[i];
        std::cout << "}" << std::endl;
    }
    for(int i = 0; i < parser.parseTable.size(); i++) {
        for (int j = 0; j < parser.parseTable[i].size(); j++) {
            Action* action = parser.parseTable[i][j];
            std::cout << "parseTable[" << i << "][" << j << "] = ";
            if (action == nullptr) {
                std::cout << "nullptr" << std::endl;
            }
            else {
                std::cout << "ActionType::" << (action->getType() == ActionType::SHIFT ? "SHIFT" : action->getType() == ActionType::REDUCE ? "REDUCE" : action->getType() == ActionType::ACCEPT ? "ACCEPT" : "UNKNOWN") << std::endl;
                if (action->getType() == ActionType::REDUCE) {
                    REDUCE* rd = static_cast<REDUCE*>(action);
                    std::cout << "  REDUCE grammar: " << rd->grammar->name << ", ruleIndex: " << rd->ruleIndex << std::endl;
                }
                else if (action->getType() == ActionType::SHIFT) {
                    SHIFT* sh = static_cast<SHIFT*>(action);
                    std::cout << "  SHIFT stateIndex: " << sh->stateIndex << std::endl;
                }
            }
        }
    }
    ASSERT(driveLR(parser, {&a, &b}) == DriveResult::ACCEPTED);
    ASSERT(driveLR(parser, {&b}) == DriveResult::ACCEPTED);
}

// ══ Group 2: classic arithmetic-expression grammar (SLR-sufficient) ═════════
// E -> E + T | T ; T -> T * F | F ; F -> ( E ) | id
// Self-recursive/mutually-recursive rules are wired by assigning `.rules`
// AFTER declaration so the rule vector holds the real (already-addressable)
// object, not a name-matched stub - see file header for why that matters here.

struct ExprGrammar {
    Grammar plus, star, lparen, rparen, id;
    Grammar E, T, F;
    ExprGrammar() :
        plus(mkTerm("+")), star(mkTerm("*")), lparen(mkTerm("(")), rparen(mkTerm(")")), id(mkTerm("id")),
        E(mkStartSym("E", {})), T(mkNT("T", {})), F(mkNT("F", {}))
    {
        F.rules = {{&lparen, &E, &rparen}, {&id}};
        T.rules = {{&T, &star, &F}, {&F}};
        E.rules = {{&E, &plus, &T}, {&T}};
    }
    Context context() {
        Context c;
        c.setGrammars({&E, &T, &F, &plus, &star, &lparen, &rparen, &id});
        c.setStartGrammar(&E);
        return c;
    }
};

TEST(103, "test_expr_grammar_slr_table_builds_without_conflict", "E->E+T|T, T->T*F|F, F->(E)|id  =>  SLR(1) table builds with no conflict") {
    ExprGrammar g;
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
}

TEST(104, "test_expr_grammar_slr_accepts_id_plus_id_times_id", "SLR table accepts \"id+id*id\"") {
    ExprGrammar g;
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.id, &g.plus, &g.id, &g.star, &g.id}) == DriveResult::ACCEPTED);
}

TEST(105, "test_expr_grammar_slr_accepts_parenthesized_expression", "SLR table accepts \"(id+id)*id\"") {
    ExprGrammar g;
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.lparen, &g.id, &g.plus, &g.id, &g.rparen, &g.star, &g.id}) == DriveResult::ACCEPTED);
}

TEST(106, "test_expr_grammar_slr_rejects_premature_end", "SLR table rejects \"id+\" (dangling operator at end of input)") {
    ExprGrammar g;
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.id, &g.plus}) == DriveResult::NO_ACTION);
}

TEST(107, "test_expr_grammar_slr_rejects_adjacent_operands", "SLR table rejects \"id id\" (missing operator)") {
    ExprGrammar g;
    LR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.id, &g.id}) == DriveResult::NO_ACTION);
}

TEST(108, "test_expr_grammar_clr_table_builds_and_accepts", "Same grammar via CLR (canonical LR(1))  =>  builds and accepts \"id+id*id\"") {
    ExprGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.id, &g.plus, &g.id, &g.star, &g.id}) == DriveResult::ACCEPTED);
}

TEST(109, "test_expr_grammar_lalr_table_builds_and_accepts", "Same grammar via LALR(1)  =>  builds and accepts \"id+id*id\"") {
    ExprGrammar g;
    LALR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.id, &g.plus, &g.id, &g.star, &g.id}) == DriveResult::ACCEPTED);
}

// ══ Group 3: the textbook SLR-insufficient grammar ══════════════════════════
// S -> L = R | R ; L -> * R | id ; R -> L
// SLR(1) has a genuine shift/reduce conflict here (FOLLOW(R) includes '='
// even in contexts where R can't actually be followed by '='); canonical
// LR(1) and LALR(1) resolve it because their lookaheads are context-specific.

struct AssignGrammar {
    Grammar star, id, eq;
    Grammar L, R, S;
    AssignGrammar() :
        star(mkTerm("*")), id(mkTerm("id")), eq(mkTerm("=")),
        L(mkNT("L", {})), R(mkNT("R", {{&L}})), S(mkStartSym("S", {}))
    {
        L.rules = {{&star, &R}, {&id}};
        S.rules = {{&L, &eq, &R}, {&R}};
    }
    Context context() {
        Context c;
        c.setGrammars({&S, &L, &R, &star, &id, &eq});
        c.setStartGrammar(&S);
        return c;
    }
};

TEST(110, "test_slr_conflict_grammar_slr_throws", "S->L=R|R, L->*R|id, R->L  =>  SLR(1) hits a shift/reduce conflict") {
    AssignGrammar g;
    LR parser;
    ASSERT_THROW(parser.generateParseTable(g.context()), std::runtime_error);
}

TEST(111, "test_slr_conflict_grammar_clr_builds_without_conflict", "Same grammar via CLR  =>  canonical LR(1) has no conflict") {
    AssignGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
}

TEST(112, "test_slr_conflict_grammar_clr_accepts_id_eq_id", "CLR table accepts \"id=id\"") {
    AssignGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.id, &g.eq, &g.id}) == DriveResult::ACCEPTED);
}

TEST(113, "test_slr_conflict_grammar_clr_accepts_star_id_eq_id", "CLR table accepts \"*id=id\"") {
    AssignGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.star, &g.id, &g.eq, &g.id}) == DriveResult::ACCEPTED);
}

TEST(114, "test_slr_conflict_grammar_clr_accepts_bare_id", "CLR table accepts bare \"id\" (S -> R -> L -> id)") {
    AssignGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.id}) == DriveResult::ACCEPTED);
}

TEST(115, "test_slr_conflict_grammar_lalr_builds_and_accepts", "Same grammar via LALR(1)  =>  no conflict (this grammar is LALR(1)), accepts \"id=id\"") {
    AssignGrammar g;
    LALR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.id, &g.eq, &g.id}) == DriveResult::ACCEPTED);
}

// ══ Group 4: the textbook LALR-unsafe-merge grammar ═════════════════════════
// S -> aAd | bBd | aBe | bAe ; A -> c ; B -> c
// Canonical LR(1) keeps the "after a c" and "after b c" states separate
// (different lookaheads on A->c./B->c.). LALR(1) merges them because they
// share the same core, and the merged lookaheads {d,e} on both A->c. and
// B->c. create a reduce/reduce conflict that canonical LR(1) never has.

struct UnsafeMergeGrammar {
    Grammar a, b, c, d, e;
    Grammar A, B, S;
    UnsafeMergeGrammar() :
        a(mkTerm("a")), b(mkTerm("b")), c(mkTerm("c")), d(mkTerm("d")), e(mkTerm("e")),
        A(mkNT("A", {{&c}})), B(mkNT("B", {{&c}})),
        S(mkStartSym("S", {{&a, &A, &d}, {&b, &B, &d}, {&a, &B, &e}, {&b, &A, &e}})) {}
    Context context() {
        Context ctx;
        ctx.setGrammars({&S, &A, &B, &a, &b, &c, &d, &e});
        ctx.setStartGrammar(&S);
        return ctx;
    }
};

TEST(116, "test_lalr_unsafe_merge_clr_builds_without_conflict", "S->aAd|bBd|aBe|bAe, A->c, B->c  =>  canonical LR(1) has no conflict") {
    UnsafeMergeGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
}

TEST(117, "test_lalr_unsafe_merge_clr_accepts_all_four_valid_strings", "CLR accepts acd, bce, ace, bcd (all four disambiguated by lookahead)") {
    UnsafeMergeGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.a, &g.c, &g.d}) == DriveResult::ACCEPTED);
    ASSERT(driveLR(parser, {&g.b, &g.c, &g.e}) == DriveResult::ACCEPTED);
    ASSERT(driveLR(parser, {&g.a, &g.c, &g.e}) == DriveResult::ACCEPTED);
    ASSERT(driveLR(parser, {&g.b, &g.c, &g.d}) == DriveResult::ACCEPTED);
}

TEST(118, "test_lalr_unsafe_merge_clr_rejects_missing_middle_symbol", "CLR rejects \"ad\" (missing the mandatory c)") {
    UnsafeMergeGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.a, &g.d}) == DriveResult::NO_ACTION);
}

TEST(119, "test_lalr_unsafe_merge_lalr_throws_reduce_reduce_conflict", "Same grammar via LALR(1)  =>  merging introduces a reduce/reduce conflict that canonical LR(1) didn't have") {
    UnsafeMergeGrammar g;
    LALR parser;
    ASSERT_THROW(parser.generateParseTable(g.context()), std::runtime_error);
}

// ══ Group 5: the paired textbook LALR-safe-merge grammar ═══════════════════
// S -> C C ; C -> c C | d
// The states LALR(1) merges here are safe: merging never brings two
// differently-resolved reduce actions into the same cell, so LALR(1) matches
// canonical LR(1) exactly (just with fewer states).

struct SafeMergeGrammar {
    Grammar c, d;
    Grammar C, S;
    SafeMergeGrammar() : c(mkTerm("c")), d(mkTerm("d")), C(mkNT("C", {})), S(mkStartSym("S", {})) {
        C.rules = {{&c, &C}, {&d}};
        S.rules = {{&C, &C}};
    }
    Context context() {
        Context ctx;
        ctx.setGrammars({&S, &C, &c, &d});
        ctx.setStartGrammar(&S);
        return ctx;
    }
};

TEST(120, "test_lalr_safe_merge_clr_accepts_various_strings", "S->CC, C->cC|d  =>  CLR accepts dd, cdd, dcd, ccdd") {
    SafeMergeGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.d, &g.d}) == DriveResult::ACCEPTED);
    ASSERT(driveLR(parser, {&g.c, &g.d, &g.d}) == DriveResult::ACCEPTED);
    ASSERT(driveLR(parser, {&g.d, &g.c, &g.d}) == DriveResult::ACCEPTED);
    ASSERT(driveLR(parser, {&g.c, &g.c, &g.d, &g.d}) == DriveResult::ACCEPTED);
}

TEST(121, "test_lalr_safe_merge_clr_rejects_unterminated_c_run", "CLR rejects \"ccc\" (a run of c's with no terminating d)") {
    SafeMergeGrammar g;
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.c, &g.c, &g.c}) == DriveResult::NO_ACTION);
}

TEST(122, "test_lalr_safe_merge_lalr_builds_and_accepts", "Same grammar via LALR(1)  =>  no conflict (safe merge), accepts dd and cdd") {
    SafeMergeGrammar g;
    LALR parser;
    ASSERT_NO_THROW(parser.generateParseTable(g.context()));
    ASSERT(driveLR(parser, {&g.d, &g.d}) == DriveResult::ACCEPTED);
    ASSERT(driveLR(parser, {&g.c, &g.d, &g.d}) == DriveResult::ACCEPTED);
}

TEST(123, "test_lalr_safe_merge_lalr_has_fewer_or_equal_states_than_clr", "LALR(1) state count <= CLR state count, proving the merge actually collapsed states") {
    SafeMergeGrammar g1;
    CLR clrParser;
    ASSERT_NO_THROW(clrParser.generateParseTable(g1.context()));
    SafeMergeGrammar g2;
    LALR lalrParser;
    ASSERT_NO_THROW(lalrParser.generateParseTable(g2.context()));
    LESS_EQUAL(lalrParser.states.size(), clrParser.states.size());
}

// ══ Group 6: grammars that are ambiguous outright (no lookahead fixes this) ═

TEST(124, "test_ambiguous_expr_slr_throws", "E -> E + E | id (no associativity)  =>  SLR(1) hits a shift/reduce conflict") {
    Grammar plus = mkTerm("+"), id = mkTerm("id");
    Grammar E = mkStartSym("E", {});
    E.rules = {{&E, &plus, &E}, {&id}};
    Context context;
    context.setGrammars({&E, &plus, &id});
    context.setStartGrammar(&E);
    LR parser;
    ASSERT_THROW(parser.generateParseTable(context), std::runtime_error);
}

TEST(125, "test_ambiguous_expr_clr_throws", "Same grammar via CLR  =>  still conflicts; more lookahead can't fix a genuinely ambiguous grammar") {
    Grammar plus = mkTerm("+"), id = mkTerm("id");
    Grammar E = mkStartSym("E", {});
    E.rules = {{&E, &plus, &E}, {&id}};
    Context context;
    context.setGrammars({&E, &plus, &id});
    context.setStartGrammar(&E);
    CLR parser;
    ASSERT_THROW(parser.generateParseTable(context), std::runtime_error);
}

TEST(126, "test_ambiguous_expr_lalr_throws", "Same grammar via LALR  =>  still conflicts") {
    Grammar plus = mkTerm("+"), id = mkTerm("id");
    Grammar E = mkStartSym("E", {});
    E.rules = {{&E, &plus, &E}, {&id}};
    Context context;
    context.setGrammars({&E, &plus, &id});
    context.setStartGrammar(&E);
    LALR parser;
    ASSERT_THROW(parser.generateParseTable(context), std::runtime_error);
}

TEST(127, "test_reduce_reduce_ambiguous_slr_throws", "S -> A | B, A -> a, B -> a  =>  reduce/reduce conflict under SLR(1)") {
    Grammar a = mkTerm("a");
    Grammar A = mkNT("A", {{&a}});
    Grammar B = mkNT("B", {{&a}});
    Grammar S = mkStartSym("S", {{&A}, {&B}});
    Context context;
    context.setGrammars({&S, &A, &B, &a});
    context.setStartGrammar(&S);
    LR parser;
    ASSERT_THROW(parser.generateParseTable(context), std::runtime_error);
}

TEST(128, "test_reduce_reduce_ambiguous_clr_throws", "Same grammar via CLR  =>  still conflicts; A->a. and B->a. share identical lookahead {$}") {
    Grammar a = mkTerm("a");
    Grammar A = mkNT("A", {{&a}});
    Grammar B = mkNT("B", {{&a}});
    Grammar S = mkStartSym("S", {{&A}, {&B}});
    Context context;
    context.setGrammars({&S, &A, &B, &a});
    context.setStartGrammar(&S);
    CLR parser;
    ASSERT_THROW(parser.generateParseTable(context), std::runtime_error);
}

// Classic dangling-else, written ambiguously.
TEST(129, "test_dangling_else_ambiguous_clr_throws", "stmt -> IF expr THEN stmt | IF expr THEN stmt ELSE stmt | OTHER  =>  CLR hits the dangling-else shift/reduce conflict") {
    Grammar IF = mkTerm("if"), THEN = mkTerm("then"), ELSE = mkTerm("else");
    Grammar EXPR = mkTerm("expr"), OTHER = mkTerm("other");
    Grammar stmt = mkStartSym("stmt", {});
    stmt.rules = {
        {&IF, &EXPR, &THEN, &stmt},
        {&IF, &EXPR, &THEN, &stmt, &ELSE, &stmt},
        {&OTHER}
    };
    Context context;
    context.setGrammars({&stmt, &IF, &THEN, &ELSE, &EXPR, &OTHER});
    context.setStartGrammar(&stmt);
    CLR parser;
    ASSERT_THROW(parser.generateParseTable(context), std::runtime_error);
}

// ══ Group 7: the standard unambiguous dangling-else resolution ═════════════
// stmt -> matched | unmatched
// matched -> IF expr THEN matched ELSE matched | OTHER
// unmatched -> IF expr THEN stmt | IF expr THEN matched ELSE unmatched
// Splitting matched/unmatched removes the ambiguity entirely (else always
// binds to the nearest unmatched if), so this should build clean where the
// version above throws.

TEST(130, "test_dangling_else_resolved_clr_builds_without_conflict", "matched/unmatched dangling-else grammar  =>  CLR builds with no conflict") {
    Grammar IF = mkTerm("if"), THEN = mkTerm("then"), ELSE = mkTerm("else");
    Grammar EXPR = mkTerm("expr"), OTHER = mkTerm("other");
    Grammar stmt = mkStartSym("stmt", {});
    Grammar matched = mkNT("matched", {});
    Grammar unmatched = mkNT("unmatched", {});
    matched.rules = {
        {&IF, &EXPR, &THEN, &matched, &ELSE, &matched},
        {&OTHER}
    };
    unmatched.rules = {
        {&IF, &EXPR, &THEN, &stmt},
        {&IF, &EXPR, &THEN, &matched, &ELSE, &unmatched}
    };
    stmt.rules = {{&matched}, {&unmatched}};
    Context context;
    context.setGrammars({&stmt, &matched, &unmatched, &IF, &THEN, &ELSE, &EXPR, &OTHER});
    context.setStartGrammar(&stmt);
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(context));
}

TEST(131, "test_dangling_else_resolved_clr_accepts_else_binds_nearest_if", "\"if expr then if expr then other else other\" parses (else bound to the nearer if by grammar structure)") {
    Grammar IF = mkTerm("if"), THEN = mkTerm("then"), ELSE = mkTerm("else");
    Grammar EXPR = mkTerm("expr"), OTHER = mkTerm("other");
    Grammar stmt = mkStartSym("stmt", {});
    Grammar matched = mkNT("matched", {});
    Grammar unmatched = mkNT("unmatched", {});
    matched.rules = {
        {&IF, &EXPR, &THEN, &matched, &ELSE, &matched},
        {&OTHER}
    };
    unmatched.rules = {
        {&IF, &EXPR, &THEN, &stmt},
        {&IF, &EXPR, &THEN, &matched, &ELSE, &unmatched}
    };
    stmt.rules = {{&matched}, {&unmatched}};
    Context context;
    context.setGrammars({&stmt, &matched, &unmatched, &IF, &THEN, &ELSE, &EXPR, &OTHER});
    context.setStartGrammar(&stmt);
    CLR parser;
    ASSERT_NO_THROW(parser.generateParseTable(context));
    ASSERT(driveLR(parser, {&IF, &EXPR, &THEN, &IF, &EXPR, &THEN, &OTHER, &ELSE, &OTHER}) == DriveResult::ACCEPTED);
}
