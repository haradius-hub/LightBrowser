#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check that original C++ sources carry the project's SPDX identifier."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE_ROOT = ROOT / "src"
LICENSE_FILE = ROOT / "LICENSE"
SPDX = "SPDX-License-Identifier: GPL-3.0-or-later"
EXPECTED_LICENSE_TITLE = "GNU GENERAL PUBLIC LICENSE"
EXPECTED_FINAL_SECTION = "17. Interpretation of Sections 15 and 16."


def main() -> int:
    errors: list[str] = []

    if not LICENSE_FILE.is_file():
        errors.append("Missing root LICENSE file.")
    else:
        license_text = LICENSE_FILE.read_text(encoding="utf-8")
        if EXPECTED_LICENSE_TITLE not in license_text[:200]:
            errors.append("LICENSE does not appear to contain the GNU GPL text.")
        if EXPECTED_FINAL_SECTION not in license_text:
            errors.append("LICENSE appears incomplete: GPLv3 section 17 was not found.")

    if not SOURCE_ROOT.is_dir():
        errors.append("Missing src/ directory.")
    else:
        source_files = sorted(
            path for path in SOURCE_ROOT.rglob("*")
            if path.is_file() and path.suffix.lower() in {".h", ".hpp", ".c", ".cc", ".cpp", ".cxx"}
        )
        if not source_files:
            errors.append("No C/C++ source files found under src/.")
        for path in source_files:
            try:
                first_lines = "\n".join(path.read_text(encoding="utf-8").splitlines()[:5])
            except UnicodeDecodeError:
                errors.append(f"{path.relative_to(ROOT)} is not valid UTF-8.")
                continue
            if SPDX not in first_lines:
                errors.append(f"{path.relative_to(ROOT)} is missing the SPDX header in its first five lines.")

    if errors:
        print("SPDX/license compliance check failed:", file=sys.stderr)
        for error in errors:
            print(f" - {error}", file=sys.stderr)
        return 1

    print(f"SPDX/license compliance check passed for {len(source_files)} C/C++ source files.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
