"""The tests that share the work of one program do all of it, and nothing twice (hackcad_add_sharded_test).

Each program is asked for its rows (-datatags), once as a whole and once as each of its shards. A row that no shard takes, or two,
fails here; so does a function that no test runs. Nothing here knows the screens or the functions."""
import os
import subprocess
import unittest
from collections import Counter, defaultdict

from ctest_listing import tests_of_this_build

VARIABLE = "HACKCAD_TEST_SHARD"
NOT_HERE = "looked at by other runs"  # Shard::NOT_HERE: the one row, which is skipped, of a run that takes none


def rows_of(test, shard):
    """What the program would run as this shard, or as a whole (None): pairs of the function and its row, or None for one without rows."""
    environment = {**os.environ, **test.environment}
    environment.pop(VARIABLE, None)
    if shard is not None:
        environment[VARIABLE] = shard
    text = subprocess.run([test.command[0], "-datatags"], check=True, capture_output=True, encoding="utf-8", env=environment,
                          cwd=test.properties["WORKING_DIRECTORY"], timeout=120)
    lines = [line.split(" ", 2) for line in (text.stdout or text.stderr).splitlines() if line.strip()]
    return [(parts[1], parts[2] if len(parts) > 2 else None) for parts in lines]


def chosen(rows, arguments):
    """Those of the functions that the command names, or all."""
    return [row for row in rows if not arguments or row[0] in arguments]


def differences(whole, parts):
    """What the parts leave out, and what they do more than once. The row of a run that takes none counts as nothing."""
    done = Counter(row for part in parts for row in part if row[1] != NOT_HERE)
    wanted = Counter(whole)
    return sorted(map(str, (wanted - done).elements())), sorted(map(str, (done - wanted).elements()))


class Shards(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.groups = defaultdict(list)  # shell.screens_test: its shards
        for test in tests_of_this_build():
            if VARIABLE in test.environment:
                cls.groups[test.name.rsplit(".", 1)[0]].append(test)

    def test_shards_cover_all_rows(self):
        self.assertGreaterEqual(len(self.groups), 4)
        for name, tests in self.groups.items():
            with self.subTest(name):
                self.assertEqual(len({test.program for test in tests}), 1)
                everything = rows_of(tests[0], None)
                parts = [chosen(rows_of(test, test.environment[VARIABLE]), test.command[1:]) for test in tests]
                named = {argument for test in tests for argument in test.command[1:]}
                self.assertLessEqual(named, {function for function, _ in everything})  # QtTest would stop at a wrong name
                rest = next(test for test in tests if test.environment[VARIABLE] == "others")
                whole = chosen(everything, named if rest.command[1:] else [])
                self.assertGreater(len(whole), 50)
                self.assertNotIn(NOT_HERE, {row for _, row in whole})
                self.assertEqual(differences(whole, parts), ([], []))
                print("%s: %d rows and functions in %d tests" % (name, len(whole), len(tests)))

    def test_each_screen_program_does_all_of_itself_somewhere(self):
        for program in {tests[0].program for tests in self.groups.values()}:
            self.assertTrue(any(tests[0].program == program and not test.command[1:] for tests in self.groups.values() for test in tests),
                            program + " has functions that no test runs")

    def test_a_row_left_out_or_done_twice_is_found(self):
        whole = [("everyScreen", "SCR-A-01 "), ("everyScreen", "SCR-A-02 "), ("other", None)]
        self.assertEqual(differences(whole, [whole[:1], whole[1:2] + [("everyScreen", NOT_HERE)], whole[2:]]), ([], []))
        self.assertEqual(differences(whole, [whole[:1], whole[2:]])[0], [str(whole[1])])
        self.assertEqual(differences(whole, [whole[:2], whole[1:]])[1], [str(whole[1])])
        self.assertEqual(differences(whole, [whole[:2]])[0], [str(whole[2])])

    def test_a_wrong_shard_stops_the_program(self):
        test = next(iter(self.groups.values()))[0]
        for wrong in ("graphics 5/4", "graphics 0/4", "plain", "graphics 1/4x"):
            with self.assertRaises(subprocess.CalledProcessError, msg=wrong):
                rows_of(test, wrong)


if __name__ == "__main__":
    unittest.main()
