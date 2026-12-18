# Security

Nashi OS is a personal project: one person, tested on one laptop and one
desktop PC. It has not been audited. This page says what it protects, what it
does not, and how to report a problem.

## Reporting a vulnerability

Please do not publish details of a flaw before it is fixed.

- Use **Report a vulnerability** in the repository's *Security* tab on GitHub,
  if it is available; or
- open an issue that says a security problem exists, **without** the details
  (how to trigger it, an exploit), and it will be taken from there.

Only the latest version on `main` and the latest packages in the `[nashi]`
repository are maintained. Fixes land there; there are no backports.

## What Nashi protects

- **Nothing runs from free text.** Airi turns a sentence into a request, and
  Nashi Core runs it only if a registered capability handles it. A sentence is
  never passed to a shell.
- **Sensitive actions ask first** (shutting down, closing apps, trashing). The
  confirmation is a different step from the request; a program cannot answer
  "yes" for the user.
- **Other programs are not trusted.** A program that is not part of Nashi and
  asks Nashi Core for something sensitive gets a question in the desktop: once,
  always for that program and that capability, or no. The answers are listed
  and can be withdrawn in Settings › Permissions. Conversation calls to Core
  (`Ask`, `Answer`, `Resolve`) are refused to them. Nashi's own components
  that ask their own questions (Airi, Settings) are recognised by their
  executable and trusted.
- **Airi only takes a sentence from the desktop.** Otherwise another program
  could make Airi say "yes" in the user's place.
- **The window bridge is for KWin only.** The KWin script that reports and
  places windows is the only caller accepted on `org.nashi.Desktop`.
- **A journal of what Nashi did**, who asked and why, kept for 30 days and
  undoable when it can be.
- **Your data stays on the computer.** Activities, memory, journal and "where
  you were" files are in your home, readable and writable by you alone, and
  nothing is sent online. The memory never records window titles, the text of
  notifications or what you type, and it is erased after 90 days, paused with
  "don't remember anything" and forgotten with "forget the last hour".
- **Packages are signed.** The `[nashi]` repository and its packages are signed;
  pacman is set to require it, and the `nashi-keyring` package carries the key.
- **Root work is small and asks through polkit.** Writing the login settings
  runs through `pkexec` with a dedicated polkit policy; the installer, which
  exists on the live medium only, also asks through `pkexec`.

## What it does not protect

**Permissions are not a sandbox.** They cover requests made to Nashi Core. A
program running in your session has your rights: it can power off with
`systemctl`, stop your programs, read your files, or edit the file where the
permissions are kept, without asking Nashi. Only install programs you trust.
For real isolation, run untrusted programs in a Flatpak or a separate user.

Also, plainly:

- Core runs inside the shell process. A flaw in the shell is a flaw in Core.
- The intent engine is made of rules, not a model, so it cannot be tricked by
  a prompt; but a badly written rule can understand the wrong thing. That is a
  bug to report.
- Nashi relies on KWin, Qt, KDE Frameworks, polkit and greetd. Their flaws are
  theirs; keep the system updated.
- The live ISO's installer erases the disk you choose. Check the target.

## For people changing the code

- A new action is a capability with its sensitive kinds declared; do not add a
  second path that bypasses Core.
- Anything that reaches a command, a path or a D-Bus call from text typed by
  the user or sent by another program must be validated or passed as separate
  arguments, never joined into a shell string.
- Files with personal data are created readable and writable by the owner only.
- Tests must not touch the real session's configuration, shortcuts or
  notifications; the permission tests run on a private D-Bus.

See [ARCHITECTURE.md](ARCHITECTURE.md) for how Core, Airi and Calme fit
together.
