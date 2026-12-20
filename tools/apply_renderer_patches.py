"""Apply G-Diffuser's renderer patches to the libultraship submodule.

Uses `git apply`, retrying with CRLF-tolerant settings, because Windows checkouts may convert the
submodule's line endings. Fails the build loudly if a patch no longer applies.
"""
import pathlib, subprocess, sys

root = pathlib.Path(__file__).resolve().parent.parent
lus = root / "libultraship"
for patch in sorted((root / "patches").glob("libultraship-*.patch")):
    for extra in ([], ["--ignore-whitespace"]):
        r = subprocess.run(["git", "-C", str(lus), "apply", "--whitespace=nowarn", *extra, str(patch)],
                           capture_output=True, text=True)
        if r.returncode == 0:
            print(f"applied {patch.name}" + (" (ignoring whitespace)" if extra else ""))
            break
    else:
        # Last resort: normalize the target files to LF, then apply.
        text = patch.read_text()
        targets = {l[6:].strip() for l in text.splitlines() if l.startswith("+++ b/")}
        for t in targets:
            f = lus / t
            f.write_bytes(f.read_bytes().replace(b"\r\n", b"\n"))
        r = subprocess.run(["git", "-C", str(lus), "apply", "--whitespace=nowarn", str(patch)],
                           capture_output=True, text=True)
        if r.returncode != 0:
            sys.exit(f"could not apply {patch.name}:\n{r.stderr}")
        print(f"applied {patch.name} (after normalizing line endings)")
