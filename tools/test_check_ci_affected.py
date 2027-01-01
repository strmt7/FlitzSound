"""Invented exact change metadata controls; no Git, source body or network."""
import unittest
from pathlib import Path
from check_ci_affected import MAX_WIRE, MAX_ROWS, changes, decision, Hold


def row(path, status=b"M", oldmode=b"100644", newmode=b"100644",
        oldoid=b"1"*40, newoid=b"2"*40):
    return b":" + b" ".join((oldmode, newmode, oldoid, newoid, status)) + b"\0" + path.encode() + b"\0"


class AffectedControls(unittest.TestCase):
    def test_isolated_reviewed_prose_and_guard(self):
        self.assertEqual(decision(row("docs/PLAYER_OUTPUT.md")), "ISOLATED")
        self.assertEqual(decision(row("LICENSING.md", b"A", b"000000", oldoid=b"0"*40)), "ISOLATED")
        guard = (".github/workflows/flitz-workflow-limit-guard.yml",
                 "tools/ci/flitz_workflow_size_guard.py", "tools/ci/test_flitz_workflow_size_guard.py")
        self.assertEqual(decision(b"".join(row(p) for p in guard)), "ISOLATED")

    def test_every_code_build_test_dependency_and_unknown_is_full(self):
        for p in ("core/src/codec.cpp", "tools/check_ci_shards.py", "tests/test_codec.cpp",
                  "VERSION", "CMakeLists.txt", "apps/android/build.gradle.kts",
                  "apps/windows/FlitzSound.App/FlitzSound.App.csproj", "LICENSE",
                  "LICENSES/Apache-2.0.txt", "README.md", "docs/FORMAT.md", "docs/AI_CORPUS449_FREEZE.md",
                  "docs/corpus/extra-manifest.json", "docs/new-unreviewed.md",
                  ".github/workflows/ci.yml", "tools/check_ci_affected.py"):
            self.assertEqual(decision(row("docs/PLAYER_OUTPUT.md") + row(p)), "FULL")

    def test_deletion_type_and_mode_changes_full(self):
        for mutation in (row("LICENSING.md", b"D", newmode=b"000000", newoid=b"0"*40),
                         row("docs/PLAN.md", b"T", newmode=b"120000"),
                         row("docs/ROADMAP.md", newmode=b"100755"),
                         row("docs/PLAYER_OUTPUT.md", oldmode=b"120000")):
            self.assertEqual(decision(mutation), "FULL")

    def test_first_or_unknown_or_equal_oid_full(self):
        for mutation in (row("docs/PLAN.md", b"M", oldoid=b"0"*40),
                         row("docs/PLAN.md", b"M", newoid=b"0"*40),
                         row("docs/PLAN.md", oldoid=b"2"*40),
                         row("docs/PLAN.md", b"A"),
                         row("tools/ci/flitz_workflow_size_guard.py", b"A", b"000000", oldoid=b"0"*40),
                         row("docs/PLAN.md", b"U")):
            self.assertEqual(decision(mutation), "FULL")

    def test_malformed_tuples_truncation_empty_or_noncanonical_full(self):
        good = row("docs/PLAN.md")
        for raw in (b"", good[:-1], good + b"x\0", good.replace(b":100644", b":10064"),
                    good.replace(b"1"*40, b"1"*7), good.replace(b" M\0", b" R100\0"),
                    row("../docs/PLAN.md"), row("docs//PLAN.md"), row("docs/./PLAN.md"),
                    row("docs\\PLAN.md"), row("docs/\u00e9.md")):
            self.assertEqual(decision(raw), "FULL")

    def test_duplicate_case_alias_and_size_full(self):
        good = row("docs/PLAN.md")
        self.assertEqual(decision(good+good), "FULL")
        self.assertEqual(decision(good+row("docs/Plan.md")), "FULL")
        self.assertEqual(decision(b"x"*(MAX_WIRE+1)), "FULL")
        huge = b"".join(row("docs/p%d.md"%i) for i in range(MAX_ROWS+1))
        self.assertEqual(decision(huge), "FULL")


    def test_git_status_failure_source_guard(self):
        # Source check for the actual hosted shell's command-exit gates.
        # A standalone assignment under set -e fails on a nonzero git exit;
        # nesting the same command in test -z can falsely accept empty output.
        workflow = (Path(__file__).resolve().parents[1] /
                    ".github/workflows/ci.yml").read_text(encoding="utf-8")
        pair = ('            status="$(/usr/bin/git status --porcelain --untracked-files=no)"\n'
                '            test -z "$status"\n')
        self.assertEqual(workflow.count(pair), 2)
        self.assertNotIn('test -z "$(/usr/bin/git status --porcelain --untracked-files=no)"', workflow)
        self.assertIn('            head="$(/usr/bin/git rev-parse --verify HEAD)"\n'
                      '            test "$head" = "$GITHUB_SHA"\n', workflow)
        self.assertIn('            format="$(/usr/bin/git rev-parse --show-object-format)"\n'
                      '            test "$format" = sha1\n', workflow)
        self.assertEqual(workflow.count("needs['ci-select'].result != 'success' || "
                                        "needs['ci-select'].outputs.full != 'false'"), 7)


if __name__ == "__main__":
    unittest.main()
