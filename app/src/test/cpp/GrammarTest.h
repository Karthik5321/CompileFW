#pragma once
#include <cassert>
#include <iostream>
#include <vector>
#include <string>
#include "core/Grammar/Grammar.h"
#include "core/Type/UniqueList.h"
#include "framework/test.hpp"

// ── helpers ───────────────────────────────────────────────────────────────────

// Codes 0/1 are reserved for EPSILON/END_SYMBOL (see Grammar::MIN_USER_CODE);
// every test grammar gets the next free code starting at 2.
static int nextTestGrammarCode = Grammar::MIN_USER_CODE;

Grammar mkTerm(const std::string& n) {
    return Grammar(nextTestGrammarCode++, n, GrammarType::TERMINAL, TokenDef(n, n, 0));
}

Grammar mkNT(const std::string& n, std::vector<std::vector<Grammar*>> rules) {
    return Grammar(nextTestGrammarCode++, n, GrammarType::NON_TERMINAL, std::move(rules));
}

Grammar mkNT(int code,const std::string& n, std::vector<std::vector<Grammar*>> rules) {
    return Grammar(code, n, GrammarType::NON_TERMINAL, std::move(rules));
}

Grammar mkStartSym(const std::string& n, std::vector<std::vector<Grammar*>> rules) {
    return Grammar(nextTestGrammarCode++, n, GrammarType::NON_TERMINAL, true, std::move(rules));
}

bool inFirst(const UniqueList<Grammar*>& s, const std::string& n) {
    for (const auto& g : s) if (g->name == n) return true;
    return false;
}

void assertFirst(const UniqueList<Grammar*>& got,
                 std::vector<std::string> want,
                 const std::string& label) {
    bool ok = (got.size() == want.size());
    if (ok) for (const auto& n : want) if (!inFirst(got, n)) { ok = false; break; }
    if (!ok) {
        std::cerr << "FAIL [" << label << "]: want {";
        for (size_t i = 0; i < want.size(); ++i)
            std::cerr << (i ? "," : "") << want[i];
        std::cerr << "} got {";
        for (const auto& g : got) std::cerr << g->name << " ";
        std::cerr << "}\n";
        assert(false);
    }
}

// ── FIRST set test cases ─────────────────────────────────────────────────────

// FIRST(a) = {a}  — terminal maps to itself
TEST(19, "test_first_terminal", "FIRST(a) = {a} for a terminal") {
    Grammar a = mkTerm("a");
    assertFirst(FirstSet({&a}, &a), {"a"}, "first_terminal");
}

// FIRST(ε) = {ε}  — epsilon symbol maps to itself
TEST(20, "test_first_epsilon_symbol", "FIRST(EPSILON) = {EPSILON}") {
    assertFirst(FirstSet({}, &EPSILON), {"EPSILON"}, "first_epsilon_symbol");
}

// A → a   =>   FIRST(A) = {a}
TEST(21, "test_first_nt_single_terminal", "A -> a  =>  FIRST(A) = {a}") {
    Grammar a = mkTerm("a");
    Grammar A = mkNT("A", {{&a}});
    assertFirst(FirstSet({&A}, &A), {"a"}, "first_nt_single_terminal");
}

// A → ε   =>   FIRST(A) = {ε}
TEST(22, "test_first_nt_derives_epsilon", "A -> EPSILON  =>  FIRST(A) = {EPSILON}") {
    Grammar A = mkNT("A", {{&EPSILON}});
    assertFirst(FirstSet({&A}, &A), {"EPSILON"}, "first_nt_derives_epsilon");
}

// A with no productions   =>   FIRST(A) = {}
TEST(23, "test_first_nt_no_rules", "A with no productions  =>  FIRST(A) = {}") {
    Grammar A = mkNT("A", {});
    assertFirst(FirstSet({&A}, &A), {}, "first_nt_no_rules");
}

// A → a B,   B → b   =>   FIRST(A) = {a}  — stop at leading terminal
TEST(24, "test_first_stop_at_leading_terminal", "A -> a B, B -> b  =>  FIRST(A) = {a}") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar B = mkNT("B", {{&b}});
    Grammar A = mkNT("A", {{&a, &B}});
    assertFirst(FirstSet({&A, &B}, &A), {"a"}, "first_stop_at_leading_terminal");
}

// A → B a,   B → b   =>   FIRST(A) = {b}  — leading non-terminal
TEST(25, "test_first_leading_nonterminal", "A -> B a, B -> b  =>  FIRST(A) = {b}") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar B = mkNT("B", {{&b}});
    Grammar A = mkNT("A", {{&B, &a}});
    assertFirst(FirstSet({&A, &B}, &A), {"b"}, "first_leading_nonterminal");
}

// A → B c,   B → ε   =>   FIRST(A) = {c}  — nullable prefix skipped
TEST(26, "test_first_nullable_prefix_skipped", "A -> B c, B -> EPSILON  =>  FIRST(A) = {c}") {
    Grammar c = mkTerm("c");
    Grammar B = mkNT("B", {{&EPSILON}});
    Grammar A = mkNT("A", {{&B, &c}});
    assertFirst(FirstSet({&A, &B}, &A), {"c"}, "first_nullable_prefix_skipped");
}

// A → B C d,   B → ε,   C → ε   =>   FIRST(A) = {d}  — multiple nullable prefixes
TEST(27, "test_first_multiple_nullable_prefixes", "A -> B C d, B,C -> EPSILON  =>  FIRST(A) = {d}") {
    Grammar d = mkTerm("d");
    Grammar B = mkNT("B", {{&EPSILON}});
    Grammar C = mkNT("C", {{&EPSILON}});
    Grammar A = mkNT("A", {{&B, &C, &d}});
    assertFirst(FirstSet({&A, &B, &C}, &A), {"d"}, "first_multiple_nullable_prefixes");
}

// A → B C,   B → ε,   C → ε   =>   FIRST(A) = {ε}  — all nullable → ε propagates up
TEST(28, "test_first_all_nullable_propagates_epsilon", "A -> B C, B,C -> EPSILON  =>  FIRST(A) = {EPSILON}") {
    Grammar B = mkNT("B", {{&EPSILON}});
    Grammar C = mkNT("C", {{&EPSILON}});
    Grammar A = mkNT("A", {{&B, &C}});
    assertFirst(FirstSet({&A, &B, &C}, &A), {"EPSILON"}, "first_all_nullable_propagates_epsilon");
}

// A → a | b   =>   FIRST(A) = {a, b}  — multiple productions form a union
TEST(29, "test_first_multiple_productions_union", "A -> a | b  =>  FIRST(A) = {a, b}") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar A = mkNT("A", {{&a}, {&b}});
    assertFirst(FirstSet({&A}, &A), {"a", "b"}, "first_multiple_productions_union");
}

// A → a | b | c   =>   FIRST(A) = {a, b, c}  — three terminal alternatives
TEST(30, "test_first_three_terminal_alternatives", "A -> a | b | c  =>  FIRST(A) = {a, b, c}") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar c = mkTerm("c");
    Grammar A = mkNT("A", {{&a}, {&b}, {&c}});
    assertFirst(FirstSet({&A}, &A), {"a", "b", "c"}, "first_three_terminal_alternatives");
}

// A → ε | a   =>   FIRST(A) = {ε, a}
TEST(31, "test_first_epsilon_and_terminal_alt", "A -> EPSILON | a  =>  FIRST(A) = {EPSILON, a}") {
    Grammar a = mkTerm("a");
    Grammar A = mkNT("A", {{&EPSILON}, {&a}});
    assertFirst(FirstSet({&A}, &A), {"EPSILON", "a"}, "first_epsilon_and_terminal_alt");
}

// A → a | B,   B → b   =>   FIRST(A) = {a, b}  — mixed direct and indirect
TEST(32, "test_first_mixed_terminal_and_nonterminal_alt", "A -> a | B, B -> b  =>  FIRST(A) = {a, b}") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar B = mkNT("B", {{&b}});
    Grammar A = mkNT("A", {{&a}, {&B}});
    assertFirst(FirstSet({&A, &B}, &A), {"a", "b"}, "first_mixed_terminal_and_nonterminal_alt");
}

// A → B,   B → C,   C → c   =>   FIRST(A) = {c}  — three-level indirect chain
TEST(33, "test_first_indirect_chain", "A -> B, B -> C, C -> c  =>  FIRST(A) = {c}") {
    Grammar c = mkTerm("c");
    Grammar C = mkNT("C", {{&c}});
    Grammar B = mkNT("B", {{&C}});
    Grammar A = mkNT("A", {{&B}});
    assertFirst(FirstSet({&A, &B, &C}, &A), {"c"}, "first_indirect_chain");
}

// A → B C,   B → b | ε,   C → c   =>   FIRST(A) = {b, c}
TEST(34, "test_first_nullable_nt_multiple_alternatives", "A -> B C, B -> b | EPSILON, C -> c  =>  FIRST(A) = {b, c}") {
    Grammar b = mkTerm("b");
    Grammar c = mkTerm("c");
    Grammar B = mkNT("B", {{&b}, {&EPSILON}});
    Grammar C = mkNT("C", {{&c}});
    Grammar A = mkNT("A", {{&B, &C}});
    assertFirst(FirstSet({&A, &B, &C}, &A), {"b", "c"}, "first_nullable_nt_multiple_alternatives");
}

// A → B,   B → ε | b   =>   FIRST(A) = {ε, b}  — ε propagates through a NT
TEST(35, "test_first_nullable_propagates_through_nt", "A -> B, B -> EPSILON | b  =>  FIRST(A) = {EPSILON, b}") {
    Grammar b = mkTerm("b");
    Grammar B = mkNT("B", {{&EPSILON}, {&b}});
    Grammar A = mkNT("A", {{&B}});
    assertFirst(FirstSet({&A, &B}, &A), {"EPSILON", "b"}, "first_nullable_propagates_through_nt");
}

// A → B C D E f,   B C D E → ε   =>   FIRST(A) = {f}  — long nullable prefix chain
TEST(36, "test_first_long_nullable_chain", "A -> B C D E f, B..E -> EPSILON  =>  FIRST(A) = {f}") {
    Grammar f = mkTerm("f");
    Grammar B = mkNT("B", {{&EPSILON}});
    Grammar C = mkNT("C", {{&EPSILON}});
    Grammar D = mkNT("D", {{&EPSILON}});
    Grammar E = mkNT("E", {{&EPSILON}});
    Grammar A = mkNT("A", {{&B, &C, &D, &E, &f}});
    assertFirst(FirstSet({&A, &B, &C, &D, &E}, &A), {"f"}, "first_long_nullable_chain");
}

// Left recursion: A → A a | b   =>   FIRST(A) = {b}  — must not infinite-loop
TEST(37, "test_first_left_recursion_terminates", "A -> A a | b  =>  FIRST(A) = {b}, must not infinite-loop") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar A_ref = mkNT("A", {});             // same name, used as self-reference
    Grammar A = mkNT("A", {{&A_ref, &a}, {&b}});
    assertFirst(FirstSet({&A}, &A), {"b"}, "first_left_recursion_terminates");
}

// Mutual recursion: A → B,   B → A   =>   FIRST(A) = {}  — must not infinite-loop
TEST(38, "test_first_mutual_recursion_terminates", "A -> B, B -> A  =>  FIRST(A) = {}, must not infinite-loop") {
    Grammar A_ref = mkNT("A", {});
    Grammar B = mkNT("B", {{&A_ref}});
    Grammar A = mkNT("A", {{&B}});
    assertFirst(FirstSet({&A, &B}, &A), {}, "first_mutual_recursion_terminates");
}

// Right recursion: A → a A | ε   =>   FIRST(A) = {a, ε}
TEST(39, "test_first_right_recursion", "A -> a A | EPSILON  =>  FIRST(A) = {a, EPSILON}") {
    Grammar a = mkTerm("a");
    Grammar A_ref = mkNT("A", {});             // self-reference placeholder
    Grammar A = mkNT("A", {{&a, &A_ref}, {&EPSILON}});
    assertFirst(FirstSet({&A}, &A), {"a", "EPSILON"}, "first_right_recursion");
}

// Start symbol behaves like a non-terminal: S → a   =>   FIRST(S) = {a}
TEST(40, "test_first_start_symbol_like_nonterminal", "S -> a  =>  FIRST(S) = {a}") {
    Grammar a = mkTerm("a");
    Grammar S = mkStartSym("S", {{&a}});
    assertFirst(FirstSet({&S}, &S), {"a"}, "first_start_symbol_like_nonterminal");
}

// ── FOLLOW set test cases ────────────────────────────────────────────────────

// Start symbol always has $ in its FOLLOW set
// S → a   =>   FOLLOW(S) = {$}
TEST(41, "test_follow_start_symbol_has_dollar", "S -> a  =>  FOLLOW(S) = {$}") {
    Grammar a = mkTerm("a");
    Grammar S = mkStartSym("S", {{&a}});
    assertFirst(FollowSet({&S}, &S), {"$"}, "follow_start_symbol_has_dollar");
}

// S → A b   =>   FOLLOW(A) = {b}  — terminal directly after symbol
TEST(42, "test_follow_terminal_directly_after", "S -> A b  =>  FOLLOW(A) = {b}") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar A = mkNT("A", {{&a}});
    Grammar S = mkStartSym("S", {{&A, &b}});
    assertFirst(FollowSet({&S, &A}, &A), {"b"}, "follow_terminal_directly_after");
}

// S → A B,   B → b   =>   FOLLOW(A) = {b}  — non-terminal follows, use FIRST(B)
TEST(43, "test_follow_nonterminal_directly_after", "S -> A B, B -> b  =>  FOLLOW(A) = {b}") {
    Grammar b = mkTerm("b");
    Grammar A = mkNT("A", {});
    Grammar B = mkNT("B", {{&b}});
    Grammar S = mkStartSym("S", {{&A, &B}});
    assertFirst(FollowSet({&S, &A, &B}, &A), {"b"}, "follow_nonterminal_directly_after");
}

// S → a A   =>   FOLLOW(A) = {$}  — symbol at end of start production
TEST(44, "test_follow_end_of_start_production_gets_dollar", "S -> a A  =>  FOLLOW(A) = {$}") {
    Grammar a = mkTerm("a");
    Grammar A = mkNT("A", {});
    Grammar S = mkStartSym("S", {{&a, &A}});
    assertFirst(FollowSet({&S, &A}, &A), {"$"}, "follow_end_of_start_production_gets_dollar");
}

// S → A B   =>   FOLLOW(B) = {$}  — last symbol inherits FOLLOW(S) = {$}
TEST(45, "test_follow_last_symbol_inherits_start_dollar", "S -> A B  =>  FOLLOW(B) = {$}") {
    Grammar a = mkTerm("a");
    Grammar A = mkNT("A", {{&a}});
    Grammar B = mkNT("B", {{&a}});
    Grammar S = mkStartSym("S", {{&A, &B}});
    assertFirst(FollowSet({&S, &A, &B}, &B), {"$"}, "follow_last_symbol_inherits_start_dollar");
}

// S → A B,   B → b | ε   =>   FOLLOW(A) = {b, $}  — nullable suffix
TEST(46, "test_follow_nullable_suffix_adds_parent_follow", "S -> A B, B -> b | EPSILON  =>  FOLLOW(A) = {b, $}") {
    Grammar b = mkTerm("b");
    Grammar A = mkNT("A", {});
    Grammar B = mkNT("B", {{&b}, {&EPSILON}});
    Grammar S = mkStartSym("S", {{&A, &B}});
    assertFirst(FollowSet({&S, &A, &B}, &A), {"b", "$"}, "follow_nullable_suffix_adds_parent_follow");
}

// S → A B C,   B → ε,   C → c | ε   =>   FOLLOW(A) = {c, $}
TEST(47, "test_follow_multiple_nullable_after", "S -> A B C, B -> EPSILON, C -> c | EPSILON  =>  FOLLOW(A) = {c, $}") {
    Grammar c = mkTerm("c");
    Grammar A = mkNT("A", {});
    Grammar B = mkNT("B", {{&EPSILON}});
    Grammar C = mkNT("C", {{&c}, {&EPSILON}});
    Grammar S = mkStartSym("S", {{&A, &B, &C}});
    assertFirst(FollowSet({&S, &A, &B, &C}, &A), {"c", "$"}, "follow_multiple_nullable_after");
}

// S → A B C,   B → ε,   C → ε   =>   FOLLOW(A) = {$}  — all suffix nullable
TEST(48, "test_follow_all_suffix_nullable_falls_through_to_dollar", "S -> A B C, B,C -> EPSILON  =>  FOLLOW(A) = {$}") {
    Grammar A = mkNT("A", {});
    Grammar B = mkNT("B", {{&EPSILON}});
    Grammar C = mkNT("C", {{&EPSILON}});
    Grammar S = mkStartSym("S", {{&A, &B, &C}});
    assertFirst(FollowSet({&S, &A, &B, &C}, &A), {"$"}, "follow_all_suffix_nullable_falls_through_to_dollar");
}

// S → A b | c A d   =>   FOLLOW(A) = {b, d}  — A in two separate productions
TEST(49, "test_follow_multiple_productions_union", "S -> A b | c A d  =>  FOLLOW(A) = {b, d}") {
    Grammar b = mkTerm("b");
    Grammar c = mkTerm("c");
    Grammar d = mkTerm("d");
    Grammar A = mkNT("A", {});
    Grammar S = mkStartSym("S", {{&A, &b}, {&c, &A, &d}});
    assertFirst(FollowSet({&S, &A}, &A), {"b", "d"}, "follow_multiple_productions_union");
}

// S → A a A b   =>   FOLLOW(A) = {a, b}  — same symbol twice in one rule
TEST(50, "test_follow_symbol_twice_in_same_rule", "S -> A a A b  =>  FOLLOW(A) = {a, b}") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar A_stub = mkNT(nextTestGrammarCode, "A", {});           // same name, used inside S's rule
    Grammar A = mkNT("A", {});
    Grammar S = mkStartSym("S", {{&A_stub, &a, &A_stub, &b}});
    assertFirst(FollowSet({&S, &A}, &A), {"a", "b"}, "follow_symbol_twice_in_same_rule");
}

// S → A B,   B → C   =>   FOLLOW(C) = {$}  — two-level FOLLOW chain
TEST(51, "test_follow_chained_two_levels", "S -> A B, B -> C  =>  FOLLOW(C) = {$}") {
    Grammar A = mkNT("A", {});
    Grammar C = mkNT("C", {});
    Grammar B = mkNT("B", {{&C}});
    Grammar S = mkStartSym("S", {{&A, &B}});
    assertFirst(FollowSet({&S, &A, &B}, &C), {"$"}, "follow_chained_two_levels");
}

// S → X Y,   X → A,   Y → y   =>   FOLLOW(A) = {y}  — FOLLOW inherited through intermediate NT
TEST(52, "test_follow_inherited_through_intermediate_nt", "S -> X Y, X -> A, Y -> y  =>  FOLLOW(A) = {y}") {
    Grammar y = mkTerm("y");
    Grammar A = mkNT("A", {});
    Grammar X = mkNT("X", {{&A}});
    Grammar Y = mkNT("Y", {{&y}});
    Grammar S = mkStartSym("S", {{&X, &Y}});
    assertFirst(FollowSet({&S, &X, &Y}, &A), {"y"}, "follow_inherited_through_intermediate_nt");
}

// S → a A | b,   A → c A | ε   =>   FOLLOW(A) = {$}  — right recursion, must not loop
TEST(53, "test_follow_right_recursion_no_loop", "S -> a A | b, A -> c A | EPSILON  =>  FOLLOW(A) = {$}, must not loop") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar c = mkTerm("c");
    Grammar A_stub = mkNT(nextTestGrammarCode, "A", {});
    Grammar A = mkNT("A", {{&c, &A_stub}, {&EPSILON}});
    Grammar S = mkStartSym("S", {{&a, &A_stub}, {&b}});
    assertFirst(FollowSet({&S, &A}, &A), {"$"}, "follow_right_recursion_no_loop");
}

// S → A a,   A → A b | c   =>   FOLLOW(A) = {b, a}  — left recursion contributes to FOLLOW
TEST(54, "test_follow_left_recursion_contributes", "S -> A a, A -> A b | c  =>  FOLLOW(A) = {b, a}") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar c = mkTerm("c");
    Grammar A_stub = mkNT(nextTestGrammarCode, "A", {});
    Grammar A = mkNT("A", {{&A_stub, &b}, {&c}});
    Grammar S = mkStartSym("S", {{&A_stub, &a}});
    assertFirst(FollowSet({&S, &A}, &A), {"b", "a"}, "follow_left_recursion_contributes");
}

// S → A a;  B → c A d  — A appears in multiple different grammars' RHS
// FOLLOW(A) = {a, d}
TEST(55, "test_follow_symbol_in_multiple_grammars_rhs", "S -> A a; B -> c A d  =>  FOLLOW(A) = {a, d}") {
    Grammar a = mkTerm("a");
    Grammar c = mkTerm("c");
    Grammar d = mkTerm("d");
    Grammar A = mkNT("A", {});
    Grammar B = mkNT("B", {{&c, &A, &d}});
    Grammar S = mkStartSym("S", {{&A, &a}});
    assertFirst(FollowSet({&S, &A, &B}, &A), {"a", "d"}, "follow_symbol_in_multiple_grammars_rhs");
}

// S → A B C d,   B → ε,   C → ε   =>   FOLLOW(A) = {d}  — long nullable suffix, hit terminal
TEST(56, "test_follow_long_nullable_suffix_reaches_terminal", "S -> A B C d, B,C -> EPSILON  =>  FOLLOW(A) = {d}") {
    Grammar d = mkTerm("d");
    Grammar A = mkNT("A", {});
    Grammar B = mkNT("B", {{&EPSILON}});
    Grammar C = mkNT("C", {{&EPSILON}});
    Grammar S = mkStartSym("S", {{&A, &B, &C, &d}});
    assertFirst(FollowSet({&S, &A, &B, &C}, &A), {"d"}, "follow_long_nullable_suffix_reaches_terminal");
}

// S → A b | X;  X → c A   =>   FOLLOW(A) = {b, $}  — two paths, one via FOLLOW inheritance
TEST(57, "test_follow_two_paths_terminal_and_dollar", "S -> A b | X; X -> c A  =>  FOLLOW(A) = {b, $}") {
    Grammar b = mkTerm("b");
    Grammar c = mkTerm("c");
    Grammar A = mkNT("A", {});
    Grammar X = mkNT("X", {{&c, &A}});
    Grammar S = mkStartSym("S", {{&A, &b}, {&X}});
    assertFirst(FollowSet({&S, &A, &X}, &A), {"b", "$"}, "follow_two_paths_terminal_and_dollar");
}

// S → A S | b,  A → a   =>   FOLLOW(A) = FIRST(S) = {a, b}  — followed by start symbol itself
TEST(58, "test_follow_symbol_followed_by_start_itself", "S -> A S | b, A -> a  =>  FOLLOW(A) = FIRST(S) = {a, b}") {
    Grammar a = mkTerm("a");
    Grammar b = mkTerm("b");
    Grammar A = mkNT("A", {{&a}});
    Grammar S_stub = mkNT("S", {});           // self-reference for S inside rules
    S_stub.selfReference = true;
    Grammar S = mkStartSym("S", {{&A, &S_stub}, {&b}});
    assertFirst(FollowSet({&S, &A}, &A), {"a", "b"}, "follow_symbol_followed_by_start_itself");
}

// A is never in any RHS and is not the start symbol   =>   FOLLOW(A) = {}
TEST(59, "test_follow_symbol_never_in_rhs", "A never appears in any RHS and is not the start symbol  =>  FOLLOW(A) = {}") {
    Grammar a = mkTerm("a");
    Grammar A = mkNT("A", {{&a}});   // A has rules but never appears in any production
    Grammar S = mkStartSym("S", {{&a}});
    assertFirst(FollowSet({&S, &A}, &A), {}, "follow_symbol_never_in_rhs");
}

// Querying FOLLOW of a terminal   =>   FOLLOW(a) = {}  — terminals have no FOLLOW set
TEST(60, "test_follow_terminal_symbol_returns_empty", "FOLLOW(a) = {} for a terminal") {
    Grammar a = mkTerm("a");
    Grammar S = mkStartSym("S", {{&a}});
    assertFirst(FollowSet({&S}, &a), {}, "follow_terminal_symbol_returns_empty");
}

// S → A B | A,   B → b   =>   FOLLOW(A) = {b, $}  — same symbol in productions of different lengths
TEST(61, "test_follow_same_symbol_trailing_and_nonterminal", "S -> A B | A, B -> b  =>  FOLLOW(A) = {b, $}") {
    Grammar b = mkTerm("b");
    Grammar A = mkNT("A", {});
    Grammar B = mkNT("B", {{&b}});
    Grammar S = mkStartSym("S", {{&A, &B}, {&A}});
    assertFirst(FollowSet({&S, &A, &B}, &A), {"b", "$"}, "follow_same_symbol_trailing_and_nonterminal");
}
