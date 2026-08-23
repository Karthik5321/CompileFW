# `UniqueList<T>`

`app/src/main/headers/core/Type/UniqueList.h`

A `std::vector`-backed set replacement. It was rewritten (previously had
several correctness bugs — see `docs/known-issues.md` for the original
state) and then adopted project-wide in place of `std::set<T>`.

## Why not `std::set`

No specific reason was given for standardizing on this type over
`std::set` other than a project preference to own the container type. It
does not require `T` to be `<`-comparable to store, insert, find, or erase —
only `operator==` is needed for those. `operator<` is only required if you
call `UniqueList<T>::operator<` itself (e.g. to order a `UniqueList<T>` as a
key inside some other ordered container).

## Requirements on `T`

| Operation | Requires on `T` |
|---|---|
| construct, `insert`, `isNonExist`, `find`, `erase`, `extend`, iteration | `operator==` |
| `UniqueList<T>::operator<` / `operator>` (comparing two lists) | `operator<` |

## Semantics vs. `std::set<T>`

- **Uniqueness**: identical — duplicates are silently ignored on insert.
- **Equality (`operator==`)**: order-independent — same elements regardless
  of insertion order count as equal (like `std::set`).
- **Ordering (`operator<`)**: order-independent — implemented by sorting
  *copies* of the backing vectors and comparing lexicographically, so two
  lists with the same content in different insertion order compare equal
  under `<` too (matches `std::set`'s sorted-tree semantics).
- **Iteration order**: **insertion order**, not sorted order. This is the
  one real semantic difference from `std::set`. Nothing in the codebase
  currently depends on sorted iteration, but don't assume it.
- **Complexity**: linear scan for `insert`/`find`/`erase`/`isNonExist`
  (`O(n)`), vs. `std::set`'s `O(log n)`. Fine for the small symbol/lookahead
  sets this is used for; would need reconsideration if used somewhere
  hot/large.

## API

```cpp
UniqueList<T> list;                        // default ctor, empty
UniqueList<T> list{a, b, c};                // initializer_list, deduped
UniqueList<T> list(std::vector<T>{...});    // from vector, deduped

list.insert(value);                         // bool: true if newly added
list.insert(first, last);                   // range insert (iterators)
list.isNonExist(value);                     // bool: true if NOT present
list.find(value);                           // iterator, or end() if absent
list.erase(value);                          // size_t: 1 if removed, 0 if absent
list.remove(index);                         // by position; throws std::out_of_range
list.get(index);                            // const T&; throws std::out_of_range
list[index];                                // same as get()
list.extend(otherVectorOrUniqueListOrInitList);
list.size(); list.empty(); list.clear();
list.begin(); list.end();                   // insertion-order iteration
list == other; list != other;               // content equality, order-independent
list < other;                               // content ordering, order-independent
```

## Where it's used

- `core/Grammar/Grammar.h` — `FirstSet`/`FollowSet` and their `*_Helper`
  functions return `UniqueList<Grammar*>` (previously `std::set<Grammar*>`).
  This is exercised by the real test suite (`GrammarTest.h`) via
  `./gradlew test`.
- `core/Parser/BottomUp/AugmentedGrammar.h` — `lookahead` field.
- `core/Parser/BottomUp/State.h` — `augmentedGrammars` field.
- `core/Parser/BottomUp/LR.h`, `core/Parser/BottomUp/LALR/LALR.h` — closure
  sets and lookahead computation.

The last three are currently dead code from the build's perspective (see
`docs/constraints.md` §4) — their use of `UniqueList` was syntax-checked
standalone with `clang++`, not exercised by `./gradlew test`.

## Tests

`app/src/test/cpp/UniqueListTest.h` — 26 cases covering construction/dedup
from all three constructors, `insert`/`erase`/`find`/`isNonExist`, bounds
checking on `get`/`remove`/`operator[]`, `extend` from all three source
types, iteration, order-independent `==`/`<`, and a non-pointer element type
(`std::string`). Registered in `app_test.cpp` via `runUniqueListTests()`.
