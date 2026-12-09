# Changes

Dates are file dates from the project history (2026).

## 1.1 — 1 December
- Calculator: the add-in writes nothing to USB until the Mac app says it is
  ready. Before this, a plugged-in cable with no Mac app running made the
  calculator slow and could hang it.
- Mac app and phrase list: only the version label changed.
- Packaging (9 December): `calculator/main.c` and `CHEMLINK.g3a` are the 1.1 build
  that was installed on the calculator on 1 December; nothing was rebuilt.

## 1.0 — 24 November
- First version: electrolysis and redox. Shares the calculator editor, USB
  link, phrase search and Mac bridge with MathLink 2.5.
- Chemistry tutor instruction for the AI (discharge rules, half-equations,
  oxidation numbers, balancing in acid and alkali, Q = It calculations,
  gas tests); answers as WRITE ON PAPER / EXPLANATION.
- 174 phrases, question forms and offline revision notes under OPTN;
  F5 symbols for `->`, `e-` and state symbols; own beaker icon.

## Packaging of the 1.0 public release (25 November)
- Calculator sources and `CHEMLINK.g3a` are byte-identical to the 1.0 build
  that was installed on the calculator on 24 November.
- Two stale texts in `bridge.py`: the USB error hint now points to
  `installer.py`, and `--check` now says "Start ChemLink" instead of "Start MathLink".
- New `installer.py` builds the Mac app from source on the user's Mac
  (no prebuilt Mac app is shipped); `--backend codex` switches the AI.

### Tutor instruction wording (25.11.2026)
`bridge.py`: the tutor instruction no longer mentions any particular school or class
(wording only; the same rules for the answer).
