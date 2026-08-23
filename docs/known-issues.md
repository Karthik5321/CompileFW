# Known Issues Log

Bugs found and fixed (or found and deliberately left open) while working on
`UniqueList.h` and the `Grammar`/`LR`/`LALR` FIRST/FOLLOW/closure logic.
Grouped by file. See `docs/constraints.md` for the design background
(especially the self-referencing-grammar "stub" pattern) that explains why
several of these happened.

## Fixed

### `core/Type/UniqueList.h`

Rewritten from scratch; the original had:

- `isExist` logic inverted (returned `false` when the value *was* found).
- `this.values` — dot-access on a class instance from inside a member
  function is fine, but the original mixed this with missing semicolons and
  it obscured what was actually a syntax error, not a `this->` issue per se.
- Missing semicolons on several statements (constructors, `insert`, `throw`,
  `extend`, `clear`).
- Constructors indexed a `std::initializer_list` with `operator[]`, which
  `std::initializer_list` doesn't support.
- `remove(int index)`: `int i,j = 0,0;` is invalid C++, and the loop never
  incremented `i` on `continue` — infinite loop on any `remove()` call.
- `clear()` did `values = {}` with a missing semicolon.
- Missing `#include <algorithm>` for `std::find`.
- No default constructor.
- `get`/`operator[]` returned by value with no const-correctness.

Fixed version adds a real set-like API (`find`, `erase`, `begin`/`end`,
`operator==`/`!=`/`<`, range `insert`) so it could stand in for `std::set`
project-wide. Full writeup: `docs/unique-list.md`.

### `std::set` → `UniqueList` replacement (project-wide)

Every `std::set` usage in the codebase was replaced with `UniqueList`:
`Grammar.h` (+ `GrammarTest.h`), `AugmentedGrammar.h`, `State.h`, `LR.h`,
`LALR.h`. Verified via `grep` that no `std::set`/`#include <set>` remains
anywhere under `app/src`.

### `Grammar::operator==` compared full `.rules` for `NON_TERMINAL`

`core/Grammar/Grammar.h`. Broke the self-reference "stub" pattern (see
`docs/constraints.md` §1–2): a stub and its real symbol share a name but not
rule content, so `==` returned `false` for "the same symbol," causing
`Follow_Helper` to never recognize where a symbol occurred in a production.
Manifested as `test_follow_right_recursion_no_loop` failing (`FOLLOW(A)`
computed as `{}` instead of `{$}`). Fixed to compare `name` only for
`NON_TERMINAL`, matching how `First_Helper` already resolves non-terminals.
Confirmed the bug pre-dated the `UniqueList` work by reproducing it against
the original `std::set`-based code before changing anything.

### `LR::closure()` trusted a rule-slot pointer's own `.rules`

`core/Parser/BottomUp/LR.h`. `nextGrammar = rules[ruleIndex][dotIndex]`
could be a stub (empty `.rules`) rather than the canonical symbol; `closure()`
read `nextGrammar->rules` directly, silently yielding zero closure items for
non-terminals that actually have productions — and stored the same stub
pointer into the newly created `AugmentedGrammar`, propagating the bug into
the *next* `closure()` call. Fixed by adding `LR::resolveGrammar()`, which
re-looks-up the symbol by `(name, type)` against `context.getGrammars()`
before trusting its fields — the same pattern `First_Helper`/`Follow_Helper`
already use. Verified with a standalone scratch program (`S -> A a`,
`A -> b A | c`, `A` referenced via a stub inside `S`): closure of the item
before `A` now correctly yields 2 items, both pointing at the canonical `A`
(2 rules), not the stub.

## Open

These were noticed but deliberately left alone — flag if you want them
picked up.

### `LR::closure()` is not a fixed point

`core/Parser/BottomUp/LR.h`. `closure()` only expands one level: given the
single `AugmentedGrammar` passed in, it adds items for each production of the
non-terminal right after the dot, but never re-closes those *newly added*
items. If `A -> B c` and `B -> D e`, closing an item positioned before `A`
yields items for `B` but never recurses to add items for `D`. A correct
closure needs a worklist/fixed-point loop that keeps processing newly
inserted items (whose own dot may precede another non-terminal) until
nothing changes. Every caller (`move()`, `generateParseTable()`) currently
gets an incomplete item set as a result.

### `LR::move()` has the same stub/pointer-identity bug `closure()` was fixed for

`core/Parser/BottomUp/LR.h`, the per-item check inside `move()`:

```cpp
if(dotIndex < columns[i]->rules[ruleIndex].size())
{
    if(state.augmentedGrammars[j].grammar->rules[ruleIndex][dotIndex] == columns[i])
```

- The bounds check indexes the *wrong* object: `columns[i]` (some unrelated
  grammar symbol, e.g. a terminal with empty `.rules`) instead of the item's
  own grammar (`state.augmentedGrammars[j].grammar`, which is what the very
  next line actually reads). If `ruleIndex >= columns[i]->rules.size()`,
  `columns[i]->rules[ruleIndex]` is an out-of-bounds `vector` access (UB),
  not just a wrong answer.
- The actual comparison, `... == columns[i]`, compares two `Grammar*` by
  pointer identity, not value. Per the "stub" convention (`docs/constraints.md`
  §1), a rule slot can legitimately hold a stub distinct from the canonical
  pointer stored in `columns`, so this comparison can silently fail to match
  a symbol against itself — the exact bug class `closure()`'s
  `resolveGrammar()` was added to fix, left unfixed here.

### `LR::move()` doesn't skip empty transitions

`core/Parser/BottomUp/LR.h`, `move()`. There's no
`if(augmentedGrammars.empty()) continue;` before building `newState` for
column `i`. Every column is processed unconditionally, so columns with no
item advancing on that symbol still create/register a state and a bogus
`parseTable` entry.

### `LR::move()` conflates shift/goto with reduce, and its ACCEPT branch is dead code

`core/Parser/BottomUp/LR.h`, the action-assignment tail of `move()`:

```cpp
if(columns[i]->type == GrammarType::NON_TERMINAL) parseTable[currentStateIndex][i] = new SHIFT(nextStateIndex);
else if(columns[i]->type == GrammarType::END_SYMBOL) parseTable[currentStateIndex][i] = new ACCEPT();
else if(columns[i]->type == GrammarType::TERMINAL) parseTable[currentStateIndex][i] = new REDUCE(nextStateIndex);
```

- Advancing the dot across *any* symbol (terminal or non-terminal) is a
  shift/goto, never a reduce. This assigns `REDUCE` to terminal transitions
  (and stuffs a *state index* into it, where a reduce action should carry a
  *rule index*) and `SHIFT` to non-terminal transitions — backwards, and
  conceptually wrong either way. Real REDUCE actions come from **completed
  items** (dot at the end of a rule) combined with each item's lookahead
  set — that logic doesn't exist anywhere in `move()`/`generateParseTable()`.
- The `END_SYMBOL` branch can never fire: `$` never appears literally inside
  a rule body (it's a lookahead-only marker produced by `FOLLOW`/
  `isStartSymbol`), so `rules[ruleIndex][dotIndex] == columns[i]` is never
  true for `columns[i]` being `END_SYMBOL`. ACCEPT actually needs to be
  derived from the completed start item having `$` in its lookahead, which
  again requires the missing "completed item" pass.

### `LR::generateParseTable()` creates one orphaned state per start-symbol alternative

`core/Parser/BottomUp/LR.h`. When the start symbol has more than one rule
(`S -> a | b`), the loop over `startGrammar->rules` pushes each alternative
as its *own* separate state:

```cpp
for(int i = 0; i < startGrammar->rules.size(); i++){
    ...
    State state(closureSet);
    state.insertAugmentedGrammar(augmentedGrammar);
    states.push_back(state);
    parseTable.push_back(...);
}
move(context,states[0]);
```

Only `states[0]` (the first alternative) is ever passed to `move()`. A
correct construction merges *all* start-rule items into one kernel, closes
that combined set once, and treats it as the single initial state. As
written, any additional start alternatives become states that are pushed
onto `states`/`parseTable` but never given outgoing transitions, and the
"first" state is missing kernel items for the sibling alternatives.

### `LALR::getlookahead()` — likely has the same stub-resolution problem, plus more

`core/Parser/BottomUp/LALR/LALR.h`:

```cpp
std::vector<Grammar*> rules = nextGrammar->rules[ruleIndex];
```

- `nextGrammar` may be a stub (same unresolved-pointer problem as the
  `closure()` bug above — not yet fixed here).
- Indexes `nextGrammar->rules` with `ruleIndex`, which is the *outer*
  augmented item's rule index, not anything meaningful for `nextGrammar`
  (a different symbol). Looks like it should instead build a sequence from
  `nextGrammar`'s *own* alternatives, or possibly this logic needs
  rethinking entirely for LALR lookahead computation.
- Computes `firstSet` via `First_Helper` but then returns the unrelated,
  still-empty `lookaheadSet` — `firstSet` is discarded. The function
  currently cannot return anything but an empty set or the augmented item's
  existing lookahead unchanged.

### `State.h` ⟷ `LR.h` circular `#include`

`State.h` includes `LR.h` and `LR.h` includes `State.h`. With `#pragma once`
guards this only breaks when `State.h` happens to be the *first* file
included in a translation unit — in that ordering, `LR.h`'s use of `State`
(`State state(closureSet);`) sees an incomplete/undeclared type. If `LR.h`
is included first instead, `State.h`'s inclusion of `LR.h` is a no-op (already
being processed) and everything resolves fine. Fragile; worth breaking with
a forward declaration if this code is ever wired into the actual build.

### `LALR::generateParseTable` signature mismatch — real compile error

`LALR.h` declares:

```cpp
void generateParseTable(std::vector<Grammar*> grammar) override;
```

but the virtual it's meant to override (`Parser::generateParseTable`, also
implemented in `LR::generateParseTable`) takes `Context`, not
`std::vector<Grammar*>`. This isn't polymorphism — it's a different
signature marked `override` on something it doesn't actually override, which
`clang++` reports as a hard error (`non-virtual member function marked
'override' hides virtual member function`) once `State.h`/`LR.h`/`LALR.h`
are all visible in the same translation unit.

### `LR::parse` / `LR::getlookahead` — declared, never defined

`LR.h` declares `AST* parse(Token* token) override;` and
`UniqueList<Grammar*> getlookahead(...)` with no bodies anywhere in the
codebase. Fine as long as nothing instantiates/links `LR` (true today, see
next item) — would be a link error the moment something does.

### `core/Parser/BottomUp/*` is not part of the active build

None of `AugmentedGrammar.h`, `State.h`, `LR.h`, `LALR/LALR.h` are
`#include`d from `app/src/main/cpp/app.cpp` or any file it pulls in, so
`./gradlew test` compiles and verifies none of it. All four of the open
issues above were only found by standalone `clang++ -fsyntax-only` checks
during this session, not by the project's own build. If/when this directory
gets wired into a real `.cpp`, expect the compile error above
(`LALR::generateParseTable`) to surface immediately, and the link errors
(`LR::parse`/`LR::getlookahead`) shortly after.
