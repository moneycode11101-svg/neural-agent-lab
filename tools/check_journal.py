"""Check new lab journal entries, leaving pre-format history untouched."""
from datetime import date
from pathlib import Path
import argparse
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
MARKER = "<!-- journal:v1 -->"
FIELDS = ("가설", "설계", "실험", "결과", "인사이트")
HEADER = re.compile(r"## (\d{4}-\d{2}-\d{2}) \| (.+)")


def check(text, prompts):
    lines = [line.strip() for line in text.splitlines()]
    if lines.count(MARKER) != 1:
        raise ValueError(f"{MARKER} 구분선을 한 줄에 한 번만 둡니다.")
    start = lines.index(MARKER) + 1
    rows = [(n, s) for n, s in enumerate(lines[start:], start + 1) if s]
    for offset in range(0, len(rows), 1 + len(FIELDS)):
        number, title = rows[offset]
        match = HEADER.fullmatch(title)
        if not match or match[2].strip() == "실험 제목":
            raise ValueError(f"{number}행에 '## YYYY-MM-DD | 실제 제목'이 필요합니다.")
        try:
            date.fromisoformat(match[1])
        except ValueError:
            raise ValueError(f"{number}행의 날짜를 확인하세요.") from None
        for i, key in enumerate(FIELDS, 1):
            prefix = f"- **{key}** "
            if offset + i >= len(rows):
                raise ValueError(f"{number}행의 기록에 {key} 항목이 없습니다.")
            n, row = rows[offset + i]
            if not row.startswith(prefix) or not row[len(prefix):].strip():
                raise ValueError(f"{n}행에 '{prefix}내용'을 적으세요.")
            if row in prompts or row[len(prefix):].strip() in {"...", "…", "-", "TBD", "TODO"}:
                raise ValueError(f"{n}행의 {key} 예시를 실제 내용이나 진행 상태로 바꾸세요.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--staged", action="store_true", help="read the Git index")
    args = parser.parse_args()

    def read(name):
        if args.staged:
            return subprocess.check_output(["git", "show", ":" + name], cwd=ROOT).decode()
        return (ROOT / name).read_text(encoding="utf-8")

    if args.staged:
        names = subprocess.check_output(
            ["git", "ls-files", "-z", ":(glob)*/JOURNAL.md"], cwd=ROOT
        ).decode().split("\0")
        journals = [name for name in names if name]
    else:
        journals = sorted(p.relative_to(ROOT).as_posix() for p in ROOT.glob("*/JOURNAL.md"))
    if not journals:
        sys.exit("검사할 JOURNAL.md가 없습니다.")
    sample = read("README.md").split("```markdown", 1)[-1].split("```", 1)[0]
    prompts = [s.strip() for s in sample.splitlines() if s.startswith("- **")]
    if len(prompts) != len(FIELDS) or any(
        not s.startswith(f"- **{key}** ") for key, s in zip(FIELDS, prompts)
    ):
        sys.exit("README.md의 다섯 줄 양식을 확인하세요.")
    failed = False
    for name in journals:
        try:
            check(read(name), prompts)
        except ValueError as problem:
            print(f"{name} — {problem}", file=sys.stderr)
            failed = True
    if failed:
        sys.exit("README.md의 '연구일지 작성법'을 확인하세요.")
    print(f"연구일지 {len(journals)}개 검사 통과")


if __name__ == "__main__":
    main()
