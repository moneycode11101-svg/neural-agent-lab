from unittest import TestCase

from check_journal import MARKER, check


ENTRY = """## 2026-12-21 | 바위 판독 대조
- **가설** 작은 바위가 축소 과정에서 사라질 수 있다.
- **설계** 같은 화면에서 해상도만 바꾼다.
- **실험** 미실시 — 비교 장면을 고르고 있다.
- **결과** 미측정 — 재생 전이다.
- **인사이트** 판단 보류 — 대조가 필요하다.
"""
PREFIX = "# Journal\n\n## 이전 자유 형식\n그대로 둔다.\n" + MARKER + "\n"


class JournalTests(TestCase):
    def test_history_empty_and_multiple_entries(self):
        for n in range(3):
            check(PREFIX + ENTRY * n, [])

    def test_missing_duplicate_reordered_blank_and_prompt(self):
        rows = ENTRY.splitlines()
        for i in range(1, 6):
            for altered in (rows[:i] + rows[i+1:], rows[:i] + rows[i:] + rows[i:i+1],
                            rows[:i] + [rows[i].split("** ")[0] + "** "] + rows[i+1:]):
                with self.subTest(rows=altered), self.assertRaises(ValueError):
                    check(PREFIX + ENTRY + "\n".join(altered), [])
        with self.assertRaises(ValueError):
            check(PREFIX + "\n".join([rows[0], rows[2], rows[1], *rows[3:]]), [])
        with self.assertRaises(ValueError):
            check(PREFIX + ENTRY, [rows[2]])

    def test_invalid_boundary_date_and_old_format(self):
        for bad in (ENTRY, PREFIX + MARKER, PREFIX + "## 2026-12-21 | 이전 방식\n- 문제",
                    PREFIX + ENTRY.replace("12-21", "02-30"), PREFIX + ENTRY + "추가 메모"):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                check(bad, [])
