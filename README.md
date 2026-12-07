# ChemLink 1.0

ChemLink is the chemistry sibling of MathLink: it turns a Casio fx-CG50
graphing calculator into a chat window for **electrolysis and redox**
homework. You type a question on the calculator (or dictate it into the Mac
microphone), press F1, and a small app on your Mac sends it to the AI you are
signed in to (Claude Code by default, or the Codex CLI). The answer comes back
to the calculator in two parts: **WRITE ON PAPER** (products, half-equations
with state symbols, working, ANSWER) and **EXPLANATION** (which ion is
discharged and why). Revision notes for the topic are on the calculator itself
and work without the Mac.

*Русская версия: [README.ru.md](README.ru.md).*

## What you need

- A **Casio fx-CG50** that can run add-ins (`.g3a` files).
- A **Mac with macOS 13 or newer** (Apple Silicon or Intel).
- A **USB data cable** for the calculator.
- **Apple Command Line Tools** (`/usr/bin/python3` and `swiftc`).
  If they are missing, run `xcode-select --install` in Terminal.
- **Your own AI sign-in**, one of:
  - **Claude Code** (default), installed and signed in with your own account, or
  - **Codex CLI**, installed and signed in with your own ChatGPT account.
- Optional: permission for the **microphone** and **speech recognition** on the
  Mac, if you want to dictate with F6.

Nothing else is bundled: no account, no key, no model. Your questions go to the
AI service under your own account and its terms.

## Install

1. Unzip `chemlink-1.0.zip`. You get a folder `ChemLink-1.0`.
2. Open **Terminal** and go into that folder, for example:
   ```sh
   cd ~/Downloads/ChemLink-1.0
   ```
3. Check that everything is in place (this changes nothing):
   ```sh
   /usr/bin/python3 installer.py --check
   ```
4. Build and install the Mac app:
   ```sh
   /usr/bin/python3 installer.py --app-only
   ```
   It is compiled on your Mac from `host/` and installed as
   `~/Applications/Chem Link.app`, plus a starter
   `~/Applications/Open ChemLink.command`. Add `--backend codex` to use Codex.
5. Put the add-in on the calculator: connect the USB cable, press **F1 (USB
   Flash)** on the calculator, then run
   ```sh
   /usr/bin/python3 installer.py --calculator-only
   ```
   The installer checks that the drive really is the calculator, keeps a copy
   of an older `CHEMLINK.g3a`, verifies the copy and ejects the drive.
   Without the installer: copy `calculator/CHEMLINK.g3a` to the top level of the
   calculator drive and eject it.

If macOS refuses to load `libusb-1.0.dylib` the first time, open **System
Settings → Privacy & Security** and allow it there. You do not need to switch
any protection off.

ChemLink and MathLink can both be installed. Only one Mac app can talk to the
calculator at a time: **quit Math Link on the Mac before you start Chem Link.**

## Every day

1. On the Mac, open `~/Applications/Open ChemLink.command` (or Chem Link.app).
2. On the calculator, open **MENU → ChemLink** *without* the cable, then plug
   the cable in. Wait for **Mac connected**.
3. Type or dictate the whole question and press **F1**.

## Typing chemistry on a calculator

- Formulae without subscripts: `H2O`, `CuSO4`, `Al2O3`.
- Charges after the formula: `Cu2+`, `Fe3+`, `Cl-`, `SO4 2-`, `Cr2O7 2-`, `MnO4-`.
- `e-` is an electron, `->` the arrow, `(aq) (s) (l) (g)` state symbols —
  all on **F5 (symbols)**.
- Short requests work too: `products CuSO4`, `half X anode`,
  `ox no Mn in MnO4-`, `balance <equation> acidic`, `ionic <equation>`,
  `2.0 A 30 min CuSO4 mass Cu`.

## Keys

| Key | What it does |
|---|---|
| **F1** / EXE | send the question; on an answer: write a reply in the same chat |
| **F2** / ALPHA | letters (abc, red key labels) or numbers (123) |
| **F3** | chat history |
| **F4** | phrase list with search |
| **F5** | symbols: `->`, `e-`, `(aq)`, `(s)`, `(l)`, `(g)`, space |
| **F6** | Mac microphone: start / stop dictation (max 45 s); check the draft, F1 sends it |
| OPTN | chat menu: history, new chat, question forms, retry, cancel, revision notes |
| F2 / F3 on an answer | pick option 1 or 2 when the AI asks to clarify |
| ↑ ↓, F5/F6 | scroll an answer, page by page |
| MENU | quit |

**Phrases (F4).** 174 question phrasings in English, such as *Define the term
electrolysis*, ready half-equations (`Cu2+ + 2e- -> Cu`), current-and-time
templates and states/charges. Type the start of a word (`elec`, `half`,
`cath`, `anode`, `redox`, `balance`, `ionic`, `plate`, `brine`, `test`,
`mass`, `volume`), pick with ↑/↓, EXE inserts at the cursor; F1 sends. The full
list is in `phrases/phrase-list.txt`.

**Question forms** (OPTN): products at the electrodes, half-equations,
observations and gas tests, electroplating and copper refining, aluminium and
brine, Q = It calculations, oxidation numbers, what is oxidised/reduced,
balancing with half-equations, ionic equations, displacement. Every form is
sent to the AI.

**Revision notes** (OPTN, offline): electrolysis basics, which ion is
discharged, common half-equations, industry, Q = It, gas tests, oxidation
numbers, balancing redox, reactivity series and displacement.

## How it works

```
 fx-CG50                      USB cable                  Mac
┌──────────────────┐   (fxlink bulk messages)   ┌─────────────────────────────┐
│ CHEMLINK.g3a     │ ─────── question ────────▶ │ Chem Link.app (window, mic) │
│ editor, phrases, │                            │   └ bridge.py (PyUSB+libusb)│
│ revision notes   │ ◀────── answer ─────────── │       └ claude -p  /  codex exec
└──────────────────┘   plain text, ≤ 7900 chars └──────────────┬──────────────┘
                                                               │ your sign-in
                                                               ▼
                                                     AI model (Claude / Codex)
```

- The calculator add-in is C on the [gint](https://git.planet-casio.com/Lephenixnoir/gint)
  kernel and shares its editor, USB link and phrase search with MathLink 2.5.
- `bridge.py` runs your CLI with a fixed chemistry-tutor instruction (cathode =
  reduction, discharge rules, Q = It with F = 96500 C/mol, gas volume 24 dm3 at
  RTP, gas tests) and no tools, turns the reply into plain ASCII and sends it
  back. Requests time out after 150 s.
- API keys in the environment are ignored on purpose: the bridge uses the CLI's
  own sign-in.
- Dictation uses Apple's Speech framework; nothing goes to the AI until you
  confirm the text on the calculator.
- Chat history is stored only on your Mac:
  `~/Library/Application Support/ChemLink/conversation.json`.

Models are set at the top of `host/bridge.py` (Claude `claude-sonnet-5-5`,
effort `medium`; Codex `gpt-6.1-sol`, reasoning `medium`, tier `fast`).

## Limits — please read

- **Answers can be wrong.** Check charges, electrons, state symbols and units.
  ChemLink is a study helper, not an authority.
- **Not for exams.** The calculator's Exam Mode blocks third-party add-ins.
- The Mac must be on, awake and online. Keyboard input is Latin letters;
  dictation also accepts Russian. Answers come in English. A question can be up
  to 2047 bytes.
- The Mac app window is in Russian; the calculator screens are in English.

## Build from source

**Mac app.** `installer.py` does it. By hand:
```sh
swiftc -O -parse-as-library -target arm64-apple-macosx13.0 \
  host/ChemLink.swift host/Voice.swift -o ChemLink
```
(use `x86_64-apple-macosx13.0` on Intel), then assemble `Chem Link.app` the same
way as MathLink: binary in `Contents/MacOS/`, `host/Info.plist` in `Contents/`,
`bridge.py`, `chat.py`, `service.py`, `topics.txt`, `lib/` in `Contents/Resources/`.

**Calculator add-in.** Install the [fxSDK](https://git.planet-casio.com/Lephenixnoir/fxsdk)
with sh-elf-gcc, gint, fxlibc and OpenLibm, then:
```sh
cd calculator
fxsdk build-cg
```
This writes `CHEMLINK.g3a`. The shipped file was built with gint 2.11.0-91 and
GCC 14.1.0; this release was not rebuilt. `calculator/make_icons.py` draws the
two 92x64 menu icons: `python3 make_icons.py icon-uns.png icon-sel.png`.

**Phrases** live in `calculator/phrases.c`; `phrases/phrase-catalog.json` has the
same data.

## Licence

MIT, see `LICENSE`. Third-party parts (gint, fxlibc, OpenLibm, libgcc inside the
`.g3a`; PyUSB and libusb in `host/lib/`) keep their own licences, listed in
`THIRD-PARTY-NOTICES.md`.

Made by NAZAROFF.STUDIO — https://nazaroff.studio
