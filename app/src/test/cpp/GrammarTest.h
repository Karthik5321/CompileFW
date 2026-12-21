#pragma once
#include <string>
#include <vector>
#include <set>
#include "core/grammar/grammar.h"
#include "framework/test.hpp"

// ── helpers ───────────────────────────────────────────────────────────────────

static void addTerm(Grammar& g, SymbolID id, const std::string& name)
{
    g.addTokenDefition(TokenDefition(id, name, name, false, 0, false));
    g.addSymbol(Symbol(id, name, true, id));
}

static void addNT(Grammar& g, SymbolID id, const std::string& name)
{
    g.addSymbol(Symbol(id, name));
}

static void addRule(Grammar& g, SymbolID lhs, std::vector<SymbolID> rhs)
{
    Rules r;
    r.id = lhs;
    r.symbols = std::move(rhs);
    g.addRule(r);
}

// ── nullable ──────────────────────────────────────────────────────────────────

TEST(100, "Nullable_DirectEpsilon", "A -> epsilon makes A nullable")
{
    Grammar g;
    addNT(g, 1, "A");
    addRule(g, 1, {});

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT(a.isNullable(1));
}

TEST(101, "Nullable_Indirect", "A -> B C with B, C nullable makes A nullable")
{
    Grammar g;
    addNT(g, 1, "A");
    addNT(g, 2, "B");
    addNT(g, 3, "C");
    // A is listed first so a single pass would miss it.
    addRule(g, 1, {2, 3});
    addRule(g, 2, {});
    addRule(g, 3, {});

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT(a.isNullable(1));
    ASSERT(a.isNullable(2));
    ASSERT(a.isNullable(3));
}

TEST(102, "Nullable_TerminalBlocks", "A -> B c with B nullable is not nullable")
{
    Grammar g;
    addNT(g, 1, "A");
    addNT(g, 2, "B");
    addTerm(g, 3, "c");
    addRule(g, 1, {2, 3});
    addRule(g, 2, {});

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT_NOT(a.isNullable(1));
    ASSERT(a.isNullable(2));
}

TEST(103, "Nullable_LeftRecursion", "A -> A b | epsilon is nullable and terminates")
{
    Grammar g;
    addNT(g, 1, "A");
    addTerm(g, 2, "b");
    addRule(g, 1, {1, 2});
    addRule(g, 1, {});

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT(a.isNullable(1));
}

TEST(104, "Nullable_TerminalsAndEnd", "Terminals and $ are never nullable")
{
    Grammar g;
    addNT(g, 1, "A");
    addTerm(g, 2, "x");
    addRule(g, 1, {2});

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT_NOT(a.isNullable(Grammar::END_SYM));
    ASSERT_NOT(a.isNullable(2));
    ASSERT_NOT(a.isNullable(1));
}

TEST(105, "Nullable_NonContiguousIds", "Symbol ids with gaps still map correctly")
{
    Grammar g;
    addNT(g, 10, "A");
    addNT(g, 42, "B");
    addRule(g, 10, {42});
    addRule(g, 42, {});

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT(a.isNullable(10));
    ASSERT(a.isNullable(42));
    ASSERT_NOT(a.isNullable(7)); // unknown id
}

TEST(106, "Nullable_NoRules", "A non-terminal with no rules is not nullable")
{
    Grammar g;
    addNT(g, 1, "A");

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT_NOT(a.isNullable(1));
}

TEST(107, "Nullable_MutualRecursionNoEpsilon", "A -> B, B -> A is not nullable and terminates")
{
    Grammar g;
    addNT(g, 1, "A");
    addNT(g, 2, "B");
    addRule(g, 1, {2});
    addRule(g, 2, {1});

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT_NOT(a.isNullable(1));
    ASSERT_NOT(a.isNullable(2));
}

TEST(108, "Nullable_SecondAlternative", "A -> a | epsilon is nullable")
{
    Grammar g;
    addNT(g, 1, "A");
    addTerm(g, 2, "a");
    addRule(g, 1, {2});
    addRule(g, 1, {});

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT(a.isNullable(1));
}

TEST(109, "Nullable_ReverseOrderChain", "A -> B, B -> C, C -> epsilon added as A, B, C needs several passes")
{
    Grammar g;
    addNT(g, 1, "A");
    addNT(g, 2, "B");
    addNT(g, 3, "C");
    addRule(g, 1, {2});
    addRule(g, 2, {3});
    addRule(g, 3, {});

    GrammarAnalysis a(g);
    a.computeNull();
    ASSERT(a.isNullable(1));
    ASSERT(a.isNullable(2));
    ASSERT(a.isNullable(3));
}

// ── rule validation ───────────────────────────────────────────────────────────

TEST(120, "AddRule_TerminalLhsThrows", "A terminal cannot be a rule's left-hand side")
{
    Grammar g;
    addTerm(g, 2, "x");
    ASSERT_THROW(addRule(g, 2, {}), std::invalid_argument);
    ASSERT(g.rules.empty());
}

TEST(121, "AddRule_EndSymbolLhsThrows", "$ cannot be a rule's left-hand side")
{
    Grammar g;
    ASSERT_THROW(addRule(g, Grammar::END_SYM, {}), std::invalid_argument);
}

TEST(122, "AddRule_UnknownLhsThrows", "A rule for an undefined symbol is rejected")
{
    Grammar g;
    ASSERT_THROW(addRule(g, 99, {}), std::invalid_argument);
}

TEST(123, "AddRule_UnknownRhsThrows", "A rule that uses an undefined symbol is rejected")
{
    Grammar g;
    addNT(g, 1, "A");
    ASSERT_THROW(addRule(g, 1, {99}), std::invalid_argument);
    ASSERT(g.rules.empty());
}

TEST(124, "AddRule_EndSymbolInRhsThrows", "$ cannot appear in a rule's right-hand side")
{
    Grammar g;
    addNT(g, 1, "A");
    ASSERT_THROW(addRule(g, 1, {Grammar::END_SYM}), std::invalid_argument);
}

TEST(125, "AddRule_ValidRulesAccepted", "Self-reference, terminals and epsilon are all valid")
{
    Grammar g;
    addNT(g, 1, "A");
    addTerm(g, 2, "a");
    ASSERT_NO_THROW(addRule(g, 1, {2, 1}));
    ASSERT_NO_THROW(addRule(g, 1, {}));
    EQUAL(2, (int)g.rules.size());
}

// ── FIRST ─────────────────────────────────────────────────────────────────────

static bool firstIs(const GrammarAnalysis& a, SymbolID id, std::set<SymbolID> expected)
{
    return a.first.at(id) == expected;
}

TEST(130, "First_Terminals", "FIRST(t) = {t} and FIRST($) = {$}")
{
    Grammar g;
    addTerm(g, 2, "a");

    GrammarAnalysis a(g);
    ASSERT(firstIs(a, 2, {2}));
    ASSERT(firstIs(a, Grammar::END_SYM, {Grammar::END_SYM}));
}

TEST(131, "First_StopsAtNonNullable", "A -> a B: B is never looked at")
{
    Grammar g;
    addNT(g, 1, "A");
    addNT(g, 2, "B");
    addTerm(g, 3, "a");
    addTerm(g, 4, "b");
    addRule(g, 1, {3, 2});
    addRule(g, 2, {4});

    GrammarAnalysis a(g);
    ASSERT(firstIs(a, 1, {3}));
}

TEST(132, "First_NullablePrefix", "S -> A B c, A -> a A | e, B -> b | e")
{
    Grammar g;
    addNT(g, 1, "S");
    addNT(g, 2, "A");
    addNT(g, 3, "B");
    addTerm(g, 4, "a");
    addTerm(g, 5, "b");
    addTerm(g, 6, "c");
    addRule(g, 1, {2, 3, 6});
    addRule(g, 2, {4, 2});
    addRule(g, 2, {});
    addRule(g, 3, {5});
    addRule(g, 3, {});

    GrammarAnalysis a(g);
    ASSERT(firstIs(a, 1, {4, 5, 6}));
    ASSERT(firstIs(a, 2, {4}));
    ASSERT(firstIs(a, 3, {5}));
}

TEST(133, "First_ReverseOrderChain", "S -> A, A -> B, B -> b added in that order")
{
    Grammar g;
    addNT(g, 1, "S");
    addNT(g, 2, "A");
    addNT(g, 3, "B");
    addTerm(g, 4, "b");
    addRule(g, 1, {2});
    addRule(g, 2, {3});
    addRule(g, 3, {4});

    GrammarAnalysis a(g);
    ASSERT(firstIs(a, 1, {4}));
    ASSERT(firstIs(a, 2, {4}));
}

TEST(134, "First_LeftRecursion", "E -> E + T | T, T -> id gives FIRST(E) = {id}")
{
    Grammar g;
    addNT(g, 1, "E");
    addNT(g, 2, "T");
    addTerm(g, 3, "+");
    addTerm(g, 4, "id");
    addRule(g, 1, {1, 3, 2});
    addRule(g, 1, {2});
    addRule(g, 2, {4});

    GrammarAnalysis a(g);
    ASSERT(firstIs(a, 1, {4}));
    ASSERT(firstIs(a, 2, {4}));
}

TEST(135, "First_EpsilonOnly", "A -> e gives FIRST(A) = {} and A nullable")
{
    Grammar g;
    addNT(g, 1, "A");
    addRule(g, 1, {});

    GrammarAnalysis a(g);
    ASSERT(firstIs(a, 1, {}));
    ASSERT(a.isNullable(1));
}

TEST(136, "First_ExpressionGrammar", "Textbook E/E'/T/T'/F grammar")
{
    Grammar g;
    addNT(g, 1, "E");  addNT(g, 2, "E'");
    addNT(g, 3, "T");  addNT(g, 4, "T'");
    addNT(g, 5, "F");
    addTerm(g, 6, "+"); addTerm(g, 7, "*");
    addTerm(g, 8, "("); addTerm(g, 9, ")");
    addTerm(g, 10, "id");
    addRule(g, 1, {3, 2});
    addRule(g, 2, {6, 3, 2});
    addRule(g, 2, {});
    addRule(g, 3, {5, 4});
    addRule(g, 4, {7, 5, 4});
    addRule(g, 4, {});
    addRule(g, 5, {8, 1, 9});
    addRule(g, 5, {10});

    GrammarAnalysis a(g);
    ASSERT(firstIs(a, 1, {8, 10}));
    ASSERT(firstIs(a, 3, {8, 10}));
    ASSERT(firstIs(a, 5, {8, 10}));
    ASSERT(firstIs(a, 2, {6}));
    ASSERT(firstIs(a, 4, {7}));
}

TEST(137, "FirstOfSeq_NullablePrefix", "FIRST(A B c) over a slice, and an empty slice")
{
    Grammar g;
    addNT(g, 1, "A");
    addNT(g, 2, "B");
    addTerm(g, 3, "a");
    addTerm(g, 4, "b");
    addTerm(g, 5, "c");
    addRule(g, 1, {3});
    addRule(g, 1, {});
    addRule(g, 2, {4});
    addRule(g, 2, {});

    GrammarAnalysis a(g);
    std::vector<SymbolID> seq = {1, 2, 5};
    bool allNullable = false;

    ASSERT(a.firstOfSeq(seq, 0, allNullable) == (std::set<SymbolID>{3, 4, 5}));
    ASSERT_NOT(allNullable);

    // A B only (slice ends before c): whole slice can vanish
    std::vector<SymbolID> ab = {1, 2};
    ASSERT(a.firstOfSeq(ab, 0, allNullable) == (std::set<SymbolID>{3, 4}));
    ASSERT(allNullable);

    // empty slice: nothing, and nullable
    ASSERT(a.firstOfSeq(seq, 3, allNullable).empty());
    ASSERT(allNullable);
}

// ── FOLLOW ────────────────────────────────────────────────────────────────────

static bool followIs(const GrammarAnalysis& a, SymbolID id, std::set<SymbolID> expected)
{
    return a.follow.at(id) == expected;
}

static const SymbolID END = Grammar::END_SYM;

TEST(140, "Follow_StartHasEnd", "FOLLOW(start) contains $")
{
    Grammar g;
    addNT(g, 1, "S");
    addTerm(g, 2, "a");
    addRule(g, 1, {2});
    g.addStartSymbol(1);

    GrammarAnalysis a(g);
    ASSERT(followIs(a, 1, {END}));
}

TEST(141, "Follow_TerminalAfter", "S -> A c gives FOLLOW(A) = {c}")
{
    Grammar g;
    addNT(g, 1, "S");
    addNT(g, 2, "A");
    addTerm(g, 3, "a");
    addTerm(g, 4, "c");
    addRule(g, 1, {2, 4});
    addRule(g, 2, {3});
    g.addStartSymbol(1);

    GrammarAnalysis a(g);
    ASSERT(followIs(a, 2, {4}));
}

TEST(142, "Follow_Position", "S -> A B c, A -> a, B -> b: each symbol uses its own rest")
{
    Grammar g;
    addNT(g, 1, "S");
    addNT(g, 2, "A");
    addNT(g, 3, "B");
    addTerm(g, 4, "a");
    addTerm(g, 5, "b");
    addTerm(g, 6, "c");
    addRule(g, 1, {2, 3, 6});
    addRule(g, 2, {4});
    addRule(g, 3, {5});
    g.addStartSymbol(1);

    GrammarAnalysis a(g);
    ASSERT(followIs(a, 2, {5}));
    ASSERT(followIs(a, 3, {6}));
}

TEST(143, "Follow_AtEnd", "S -> a A gives FOLLOW(A) = FOLLOW(S) = {$}")
{
    Grammar g;
    addNT(g, 1, "S");
    addNT(g, 2, "A");
    addTerm(g, 3, "a");
    addTerm(g, 4, "b");
    addRule(g, 1, {3, 2});
    addRule(g, 2, {4});
    g.addStartSymbol(1);

    GrammarAnalysis a(g);
    ASSERT(followIs(a, 2, {END}));
}

TEST(144, "Follow_NullableMiddle", "S -> A B c, A -> a A | e, B -> b | e")
{
    Grammar g;
    addNT(g, 1, "S");
    addNT(g, 2, "A");
    addNT(g, 3, "B");
    addTerm(g, 4, "a");
    addTerm(g, 5, "b");
    addTerm(g, 6, "c");
    addRule(g, 1, {2, 3, 6});
    addRule(g, 2, {4, 2});
    addRule(g, 2, {});
    addRule(g, 3, {5});
    addRule(g, 3, {});
    g.addStartSymbol(1);

    GrammarAnalysis a(g);
    ASSERT(followIs(a, 1, {END}));
    ASSERT(followIs(a, 2, {5, 6}));
    ASSERT(followIs(a, 3, {6}));
}

TEST(145, "Follow_ExpressionGrammar", "Textbook E/E'/T/T'/F grammar, needs a second pass")
{
    Grammar g;
    addNT(g, 1, "E");  addNT(g, 2, "E'");
    addNT(g, 3, "T");  addNT(g, 4, "T'");
    addNT(g, 5, "F");
    addTerm(g, 6, "+"); addTerm(g, 7, "*");
    addTerm(g, 8, "("); addTerm(g, 9, ")");
    addTerm(g, 10, "id");
    addRule(g, 1, {3, 2});
    addRule(g, 2, {6, 3, 2});
    addRule(g, 2, {});
    addRule(g, 3, {5, 4});
    addRule(g, 4, {7, 5, 4});
    addRule(g, 4, {});
    addRule(g, 5, {8, 1, 9});
    addRule(g, 5, {10});
    g.addStartSymbol(1);

    GrammarAnalysis a(g);
    ASSERT(followIs(a, 1, {END, 9}));
    ASSERT(followIs(a, 2, {END, 9}));
    ASSERT(followIs(a, 3, {6, END, 9}));
    ASSERT(followIs(a, 4, {6, END, 9}));
    ASSERT(followIs(a, 5, {7, 6, END, 9}));
}

TEST(146, "Follow_MutualRecursion", "A -> B x, B -> A y | z with start A")
{
    Grammar g;
    addNT(g, 1, "A");
    addNT(g, 2, "B");
    addTerm(g, 3, "x");
    addTerm(g, 4, "y");
    addTerm(g, 5, "z");
    addRule(g, 1, {2, 3});
    addRule(g, 2, {1, 4});
    addRule(g, 2, {5});
    g.addStartSymbol(1);

    GrammarAnalysis a(g);
    ASSERT(followIs(a, 1, {END, 4}));
    ASSERT(followIs(a, 2, {3}));
}

TEST(147, "Follow_SelfReferenceAtEnd", "A -> a A | e terminates with FOLLOW(A) = {$}")
{
    Grammar g;
    addNT(g, 1, "A");
    addTerm(g, 2, "a");
    addRule(g, 1, {2, 1});
    addRule(g, 1, {});
    g.addStartSymbol(1);

    GrammarAnalysis a(g);
    ASSERT(followIs(a, 1, {END}));
}

TEST(148, "Follow_NoStartSymbol", "Without a start symbol nothing gets $")
{
    Grammar g;
    addNT(g, 1, "S");
    addNT(g, 2, "A");
    addTerm(g, 3, "a");
    addRule(g, 1, {2});
    addRule(g, 2, {3});

    GrammarAnalysis a(g);
    ASSERT(followIs(a, 1, {}));
    ASSERT(followIs(a, 2, {}));
}

TEST(126, "AddStartSymbol_Validation", "Unknown or terminal start symbols are rejected")
{
    Grammar g;
    addNT(g, 1, "S");
    addTerm(g, 2, "a");
    ASSERT_THROW(g.addStartSymbol(99), std::invalid_argument);
    ASSERT_THROW(g.addStartSymbol(2), std::invalid_argument);
    ASSERT_THROW(g.addStartSymbol(Grammar::END_SYM), std::invalid_argument);
    ASSERT(g.getStartSymbol().empty());
    ASSERT_NO_THROW(g.addStartSymbol(1));
    EQUAL(1, (int)g.getStartSymbol().size());
}
