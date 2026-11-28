from pathlib import Path
files = [p for folder in ("src","plugin","tests","docs") for p in Path(folder).rglob("*") if p.suffix in (".hpp",".cpp",".py",".md")]
for p in files:
    s=p.read_text(encoding="utf-8")
    assert chr(0xfffd) not in s, f"Replacement character in {p}"
    assert not any(0x80 <= ord(c) <= 0x9f for c in s), f"C1 control in {p}"
print(f"PASS UTF-8 source and documentation ({len(files)} files)")

for p in [Path("plugin/Editor.cpp"), Path("plugin/Processor.hpp"), Path("plugin/Processor.cpp"), Path("plugin/IRLoader.hpp"), Path("src/FactoryLibrary.hpp")]:
    s=p.read_text(encoding="utf-8")
    assert s.isascii(), f"UI source must use ASCII literals or explicit Unicode code points: {p}"
editor=Path("plugin/Editor.cpp").read_text(encoding="utf-8")
assert 'LIBERTY MUSIC SOFTWARE' in editor
assert '0x00c9' in editor, "Preserve the accented product name"
print("PASS UI literal encoding and header branding")
