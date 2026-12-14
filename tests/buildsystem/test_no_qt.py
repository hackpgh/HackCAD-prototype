"""The core and its tests are free of Qt, and the check can tell (R-APP-901 TC-2)."""
import os
import unittest

from no_qt import qt_libraries, qt_symbols


class NoQt(unittest.TestCase):
    def test_core_library_has_no_qt_symbol(self):
        self.assertEqual(qt_symbols(os.environ["CORE_LIBRARY"]), [])

    def test_core_test_program_loads_no_qt(self):
        self.assertEqual(qt_libraries(os.environ["CORE_TESTS"]), [])

    @unittest.skipUnless(os.environ.get("SHELL_LIBRARY"), "the shell is not built")
    def test_the_check_finds_qt_in_the_shell(self):
        self.assertNotEqual(qt_symbols(os.environ["SHELL_LIBRARY"]), [])
        self.assertNotEqual(qt_libraries(os.environ["SHELL_TESTS"]), [])


if __name__ == "__main__":
    unittest.main()
