from pathlib import Path
files = [p for folder in ("src","plugin","tests","docs") for p in Path(folder).rglob("*") if p.suffix in (".hpp",".cpp",".py",".md")]
for p in files:
    s=p.read_text(encoding="utf-8")
    assert chr(0xfffd) not in s, f"Replacement character in {p}"
    assert not any(0x80 <= ord(c) <= 0x9f for c in s), f"C1 control in {p}"
print(f"PASS UTF-8 source and documentation ({len(files)} files)")
