# Test report

Generated: 2026-12-13 03:55 UTC
Suite: text
Engine: `OpenEgg`
Result: **15/15 checks passed (100%); 0 known gaps**

Scores count passing test cases. They do not measure total engine completeness. One integration case may count for several functions.

| System | Section | Passed | Total | Rate |
| --- | --- | ---: | ---: | ---: |
| Text | Text layout | 15 | 15 | 100% |

## Functions

| Function | Passed | Cases | Score | Status |
| --- | ---: | ---: | ---: | --- |
| `PRINTINFO` | 9 | 9 | 100% | PASS |
| `Video.createDrawList` | 0 | 0 | — | untested |
| `Video.getTextWidth` | 2 | 2 | 100% | PASS |
| `drawList.print` | 8 | 8 | 100% | PASS |
| `drawList.printArray` | 1 | 1 | 100% | PASS |
| `drawList.splitString` | 6 | 6 | 100% | PASS |

## Checks

| System / section | Test | Result | Retail basis |
| --- | --- | --- | --- |
| Text / Text layout | Split ranges use UTF-8 byte offsets | PASS | local check |
| Text / Text layout | Integer bounds keep retail float-tag defaults | PASS | local check |
| Text / Text layout | CRLF and caret create line breaks | PASS | local check |
| Text / Text layout | Split handles UTF-8 before a line break | PASS | local check |
| Text / Text layout | Split treats named icon as text | PASS | local check |
| Text / Text layout | Print keeps explicit breaks without bounds | PASS | local check |
| Text / Text layout | Print matches retail multiline vertical metrics | PASS | local check |
| Text / Text layout | Print matches retail unwrapped width | PASS | local check |
| Text / Text layout | Print matches retail multiline width | PASS | local check |
| Text / Text layout | Print matches retail UTF-8 width | PASS | local check |
| Text / Text layout | Print array joins items before drawing | PASS | local check |
| Text / Text layout | Print keeps strings longer than 512 bytes | PASS | local check |
| Text / Text layout | Print uses splitter line count | PASS | local check |
| Text / Text layout | Credit name changes before layout | PASS | local check |
| Text / Text layout | Text width ignores missing byte glyphs | PASS | local check |

These checks are local assertions, not retail output comparisons. Exact font raster/shader output, indexed FSA palettes, animated RGB transparency and timing, and region-specific accept/cancel mapping remain unverified.
