# S060 — Math accents

- **Status:** In progress (confirmed by the user on 2026-12-28) · **Order:** 65 · **Size:** M ·
  **Depends on:** S045, S046, S047
- **Basis:** `docs/stories/unrefined.md` ("Math accent attachment and flattened forms"; the original
  accent observation from 2026-11-24 while finishing S045–S047). Accents failed as unknown commands
  instead of being typeset.
  ADR 0014 keeps the parser and layout in the standard-C++ core and uses the bundled font's MATH
  table; this story adds accents without changing that architecture.

## Story

As a writer, I want common LaTeX accents over a formula's base, so that formulas such as `$\hat{x}$`,
`$\vec{v}$` and `$\widehat{AB}$` read as mathematics rather than as an error.

## Decisions

1. **The first accent set.** Parse `\hat`, `\widehat`, `\tilde`, `\widetilde`, `\bar`,
   `\overline`, `\vec`, `\dot`, `\ddot`, `\breve`, `\underline`, `\acute`, `\grave` and
   `\check`. Each takes one argument, as TeX's accents do. Other accents remain errors until a
   later story names them.
2. **Glyph accents and wide accents.** Glyph accents use the font's combining accent glyphs and
   their ink bounds. `\widehat` and `\widetilde` grow through the font's horizontal MATH variants
   or assemblies, as far as the available construction reaches. Full `MathTopAccentAttachment` and
   flattened-accent (`flac`) positioning remains a follow-up; this story centres the accent on the
   base and accounts for its italic correction rather than claiming complete OpenType positioning.
3. **Rules.** `\overline` and `\underline` are rules spanning the base's width, with the gap,
   thickness and extra ascender/descender from the MATH constants. They do not need a stretchable
   glyph.
4. **Existing editing and theming.** The source stays byte for byte, and the caret reveals it as for
   every other formula. Accents use the existing `math.text` and `math.error` tokens; there is no
   new visible element property and therefore no new theme token.
5. **Manual acceptance document:** `tests/data/math-accents.md` contains inline, display, wide,
   rule and compound-base examples for checking the actual editor.

## Acceptance scenarios

**Scenario: common accents are typeset**
- Given `$\hat{x}$`, `$\vec{v}$`, `$\bar{z}$`, `$\tilde{a}$`, `$\dot{x}$`, `$\ddot{x}$`,
  `$\breve{x}$`, `$\acute{x}$`, `$\grave{x}$` and `$\check{x}$` with the caret elsewhere
- Then every formula lays out without `math.error`, and each has a base glyph and an accent glyph

**Scenario: wide accents and rules cover their bases**
- Given `$\widehat{AB}$`, `$\widetilde{AB}$`, `$\overline{AB}$` and `$\underline{AB}$`
- Then the wide accents use a horizontal variant or assembly when one reaches the base width, and
  both rules span the base width

**Scenario: accents compose with existing math**
- Given `$\hat{\frac{a}{b}}$`, `$\vec{f}_x$` and `$\widehat{x^2}$`
- Then the accent, fraction, script and wide accent all lay out without error

**Scenario: display math and the manual sample**
- Given `tests/data/math-accents.md` with the caret outside a formula
- Then its inline and display formulas typeset, and putting the caret on a formula reveals its source

**Scenario: malformed accents stay readable**
- Given `$\hat$`, `$\vec$` and `$\overline{abc$`
- Then the formulas keep their source in `math.error` with the parser's missing-argument or
  missing-brace reason

## Tests

- Core (`tests/core/test_s060_math_accents.cpp`, suite `S060_MathAccents`): every command in
  decision 1, accent placement and italic correction, horizontal variants and assemblies, rule
  geometry from the MATH constants, compound bases, malformed arguments, and arbitrary input.
- UI (`tests/ui/tst_s060_math_accents.cpp`, `tst_s060_math_accents`): every formula of the manual
  document lays out with the bundled STIX font, and the same document opens in the editor. The
  existing S045–S047 UI tests cover the shared painting path; `HITOKOTO_MATH_PREVIEW` can write a
  picture of the manual document.

## Implementation

- `math_parse.cpp`: an accent node with its base and accent kind; command arguments use the existing
  argument and nesting rules.
- `math_layout.cpp`: accent boxes from glyph ink bounds, centring with italic correction, horizontal
  stretching through the existing MATH constructions, and over/under rules from the MATH constants.
- `tests/data/math-accents.md`: the manual acceptance document.

## Next

- Open `tests/data/math-accents.md` in the editor and check the accents visually; the user's
  acceptance and the Windows/macOS CI runs are still needed before the story can be In review or Done.
- Full MATH top-accent attachment and flattened-accent positioning remain in `unrefined.md`.
