# Windows installer — analysis

File: `~/Downloads/logioptionsplus_installer.exe` (PE32+, ~48 MB).

## Conclusion

This is a **WiX Burn online loader**, not a full installer. The Options+ application itself
for Windows is not in the file — Burn downloads it during installation. So there is nothing to
disassemble here except the loader itself; the Windows product is a separate binary, which is
not in the downloaded file.

## What is inside (found by carving)

- A `.wixburn` section (3 signature occurrences) — a sign of a Burn bootstrapper.
- Two embedded CABs (carved into `win_extract/payload0.cab`, `payload1.cab`):
  - `payload0.cab` — 33 files with obfuscated names (`0`, `u0`…`u31`): the UX engine and
    localized resource sets (one per language).
  - `payload1.cab` — 14 files (`a0`…`a13`, 212 KB…11 MB): bootstrapper engine components.
- There is no product payload (the application's MSI/EXE) in the containers — the Burn manifest with
  payloads pulls them over the network at launch.

## Strings

In the installer — the same Logitech hosts as in the agent (`id.logi.com`, `*.logitech.io`,
`*.logitechg.com.cn`), the EULA and fonts. A direct product-distribution URL in plaintext
was not found (it is in the compressed Burn manifest / built at runtime).

## To analyze the Windows version

You need to download and install the product on Windows (or pull its MSI/EXE from the Burn cache after
launch) — it is a separate binary. It is not present in the current files, so there is nothing to
proceed with on Windows.
