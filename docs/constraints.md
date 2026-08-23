# Design Constraints & Conventions

This document captures non-obvious constraints and conventions in the CompileFW
parser codebase that were discovered while fixing `UniqueList.h` and the
`Grammar`/`LR` FIRST/FOLLOW/closure logic. None of this is enforced by the
compiler — it's tribal knowledge that future changes need to respect.

## 1. Self-referencing / forward-referencing grammars (the "stub" pattern)

A `Grammar` (`core/Grammar/Grammar.h`) cannot reference itself while it is
being constructed — you can't take `&A` inside the very initializer list that
builds `A`. But grammars are routinely recursive or mutually recursive
(`A -> b A | c`, `S -> A a`, etc.), and rules are stored as raw pointers
(`std::vector<std::vector<Grammar*>>`), so *something* has to occupy that
rule slot before the real object exists.

The convention used throughout this codebase (and required by its test
suite) is a **stub**: a second `Grammar` object with the same `name` and
`type` as the real symbol, but with empty `.rules`. The stub's address is
used inside productions wherever the symbol needs to reference itself or be
referenced before it's fully built:

```cpp
Grammar A_stub = mkNT("A", {});                       // placeholder, no rules
Grammar A = mkNT("A", {{&c, &A_stub}, {&EPSILON}});    // the real symbol
Grammar S = mkStartSym("S", {{&A_stub, &a}});          // references A via the stub
```

### Consequence: symbol identity is (name, type), not pointer identity or full structural equality

Because a symbol can legitimately be represented by *multiple distinct
`Grammar` objects in memory* (the real one plus any number of stubs), no code
may treat a `Grammar*` pulled out of a rule slot as authoritative for
anything beyond `name` + `type`. In particular:

- **Don't compare grammars via `operator==` expecting deep/structural
  equality for non-terminals.** `Grammar::operator==` for `NON_TERMINAL`
  compares by `name` only (see below) — this was a bug fix, not the
  original behavior.
- **Don't read `.rules` (or other content fields) directly off a `Grammar*`
  taken from inside a production.** It might be a stub with empty/stale
  `.rules`. Always re-resolve the pointer by name (and type) against the
  authoritative symbol list — `context.getGrammars()` in `Context`, or the
  `grammarList` parameter threaded through `First_Helper`/`Follow_Helper`
  — before trusting its fields.

### Who gets this right / wrong

| Code | Resolves by name before reading fields? |
|---|---|
| `First_Helper` / `Follow_Helper` (Grammar.h) | ✅ yes — iterates `grammarList` and matches `currentGrammar->name == grammar->name` |
| `LR::closure()` (LR.h) | ✅ yes, as of the `resolveGrammar()` fix — previously read `nextGrammar->rules` directly off whatever pointer sat in the rule slot, silently producing an empty closure whenever the dot landed on a stub |
| `LALR::getlookahead()` (LALR.h) | ❌ **not audited / likely still broken** — see `docs/known-issues.md` |

If you add new traversal code over grammar rules, follow the
`First_Helper`/`resolveGrammar()` pattern: look the symbol up by name in the
canonical list before touching anything other than `name`/`type` on it.

## 2. `Grammar::operator==` semantics

```
TERMINAL      : same name AND same tokenDef
NON_TERMINAL  : same name only (rules are NOT compared)
EPSILON       : always equal to any other EPSILON/END_SYMBOL of that branch
END_SYMBOL    : always equal to any other EPSILON/END_SYMBOL of that branch
```

The `NON_TERMINAL` case originally also compared `.rules`, which broke
because of the stub pattern above (a stub and its real symbol have the same
name but different — usually empty vs. non-empty — rules, so they compared
unequal, which broke every algorithm that identifies "is this rule position
the symbol I'm looking for" via `==`). Fixed to name-only, matching how
`First_Helper` already resolved non-terminals independently of `==`.

`Grammar::operator==` is currently only used in `Follow_Helper` (two call
sites). If you add new call sites, remember it will consider *any* two
non-terminals with the same name equal, regardless of their rule content —
by design, per the stub convention above.

## 3. `UniqueList<T>` equality/ordering is content-based, not insertion-order-based

`UniqueList` (see `docs/unique-list.md`) is a `std::vector`-backed set
replacement. Its `operator==` is order-independent (same elements, any
order, count as equal), and its `operator<` sorts *copies* of the backing
vectors before comparing, so it's also order-independent — matching
`std::set`'s semantics even though the underlying storage isn't sorted.
**Iteration order, however, is insertion order**, not sorted order — this
differs from `std::set` and matters if any code was relying on sorted
iteration (none currently does, but watch for it).

## 4. Only code reachable from `app.cpp` / `app_test.cpp` is actually compiled

The Gradle `cpp-application`/`cpp-unit-test` build only compiles headers
that are transitively `#include`d from a `.cpp` file under `app/src/main/cpp`
or `app/src/test/cpp`. As of this work, `core/Parser/BottomUp/*` (
`AugmentedGrammar.h`, `State.h`, `LR.h`, `LALR/LALR.h`) are **not** included
from anywhere and are effectively dead code — `./gradlew test` gives no
signal about whether they even compile. Verification for that directory in
this session was done with standalone `clang++ -fsyntax-only` / scratch
executables, not the real build. See `docs/known-issues.md` for the
compile-time issues this has let slip through (circular include, an
`override` signature mismatch, undefined-but-declared members).

## 5. The test harness has no isolation between suites

Tests in `app/src/test/cpp/*Test.h` use `assert()` to fail. A failed
`assert()` calls `abort()` and kills the *entire* test binary immediately —
any suite that hasn't run yet in `main()` (`app_test.cpp`) never executes and
never prints its `PASS:` lines, even if it has nothing to do with the
failure. When adding a new test suite, consider where you register it in
`main()`: a pre-existing failure earlier in the list will silently prevent
your new suite from ever being verified by `./gradlew test`. (This is
exactly what happened with `UniqueListTest` vs. the pre-existing
`test_follow_right_recursion_no_loop` failure — resolved by both reordering
the runner and fixing the underlying bug.)

## 6. Parser scope was capped at LALR(1); lookahead type has since moved to length-k sequences

The bottom-up parser stack (`core/Parser/BottomUp/LR.h`, `LALR/LALR.h`) was
originally scoped to go no further than LALR(1), and building a
tuple-based lookahead type was explicitly ruled out. That decision was
**revisited**: `AugmentedGrammar::lookahead` is now
`UniqueList<std::vector<Grammar*>>` (a set of symbol *sequences*) instead of
`UniqueList<Grammar*>` (a set of individual symbols), which is the field-type
half of real LR(k)/LALR(k) lookahead.

**Only the type changed so far.** The surrounding logic was updated to the
minimum needed to keep compiling under the new type, not rewritten for
k > 1 semantics:

- `Parser`/`LR::lookahead` (the `int` count, via `LALR::setLookahead(int)`)
  is still effectively pinned at `1` by `LALR`'s constructor — nothing
  threads a configurable `k` through `closure()`/`getlookahead()` yet.
- Every lookahead sequence produced by `LR.h` (`generateParseTable`'s start
  state, `closure()`) is still a single-element vector (one terminal), i.e.
  the LALR(1) case expressed in the new type.
- `LR::move()`'s REDUCE/ACCEPT column matching only reads
  `lookaheadSequence[0]` (skipping empty sequences) — it does not match
  multi-symbol lookahead against upcoming input. Extending that is real
  design work, not a type-propagation change.
- `LALR::getlookahead()`'s pre-existing bugs (wrong `ruleIndex` used against
  `nextGrammar`, discarding the computed `firstSet` and returning the empty
  `lookaheadSet` instead, no stub resolution) are unchanged — see
  `docs/known-issues.md`. Its `newSequence` construction now flattens each
  lookahead sequence's symbols in, which is behavior-preserving for the
  current all-length-1 case but not a real `FIRST_k`.

If/when this gets pushed further (actual `k`-length lookahead computation,
`FIRST_k` in `closure()`/`getlookahead()`, multi-symbol table matching),
treat this section as superseded and update it — don't assume the type
change alone means k > 1 is supported end-to-end.

## 7. `Grammar::code` — 0 and 1 are reserved by the framework

Every `Grammar` constructor takes a leading `int code`. Codes `0` and `1` are
reserved for the two framework sentinel globals declared at the bottom of
`Grammar.h`:

```cpp
Grammar EPSILON(0, "EPSILON", GrammarType::EPSILON, ...);
Grammar END_SYMBOL(1, "$", GrammarType::END_SYMBOL, ...);
```

Any `Grammar` you construct yourself (any `TERMINAL`/`NON_TERMINAL` symbol)
must use `Grammar::MIN_USER_CODE` (`= 2`) or higher. This is enforced at
construction time: every constructor calls a private `checkCode(code, type)`
helper that `assert`s `code >= MIN_USER_CODE` unless `type` is `EPSILON` or
`END_SYMBOL` — so building a user symbol with code `0` or `1` aborts
immediately rather than silently colliding with a sentinel in any future
code-indexed table (parse tables, symbol arrays, etc. are the reason this
field exists even though nothing reads it yet).

When writing code that constructs `Grammar` objects — test helpers, grammar
builders, throwaway/synthetic grammars like `LALR::getlookahead()`'s `TEMP`
symbol — always pass `Grammar::MIN_USER_CODE` or an incrementing counter
seeded from it, never a literal `0`/`1`.

## 8. Only the default parser table constructions are supported: LR, SLR, LALR(1), CLR(1)

Currently we only support default CLR(1), LALR(1), LR, and SLR table
construction. No other lookahead scheme is currently supported — see also
section 6 above, which covers how `AugmentedGrammar::lookahead`'s type
changed to sequences but the surrounding logic is still pinned at k=1.
Don't assume LR(k)/LALR(k) for k > 1 works end-to-end just because the type
allows it.
