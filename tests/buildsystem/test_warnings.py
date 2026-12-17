"""A warning in our code stops the build, one in a library header does not (R-APP-904 TC-3); and the mistakes that only
Linux or Windows found stop this build too (#179)."""
import os
import subprocess
import sys
import unittest

WINDOWS = sys.platform == "win32"
LIBCXX = os.environ.get("LIBCXX", "").upper() in ("1", "ON", "TRUE", "YES")


class Warnings(unittest.TestCase):
    def build(self, target):
        done = subprocess.run([os.environ["CMAKE"], "--build", os.environ["BUILD_DIR"], "--config",
                               os.environ.get("CONFIG") or "Debug", "--target", target],
                              capture_output=True, text=True)
        return done.returncode, done.stdout + done.stderr

    def assert_refused(self, target, *words):
        code, output = self.build(target)
        self.assertNotEqual(code, 0, f"{target} compiled:\n{output}")
        for word in words:
            self.assertIn(word, output)

    def test_unused_variable_in_our_code_stops_the_build(self):
        self.assert_refused("probe_own_warning", "-Wunused-variable")

    def test_unused_variable_in_a_library_header_does_not(self):
        code, output = self.build("probe_library_warning")
        self.assertEqual(code, 0, output)

    def test_designated_initializer_without_a_field_stops_the_build(self):
        """Fails, never skips, on a compiler without the warning: then only Linux and Windows would find it."""
        self.assert_refused("probe_designated_field", "missing-designated-field-initializers")

    def test_name_of_a_windows_macro_stops_the_build(self):
        self.assert_refused("probe_windows_name")

    @unittest.skipIf(WINDOWS, "the functions of unistd.h do not exist on Windows")
    def test_helper_named_like_a_system_function_stops_the_build(self):
        self.assert_refused("probe_system_name", "too few arguments")

    @unittest.skipUnless(LIBCXX, "only libc++ is told not to include what nobody asked for")
    def test_missing_include_stops_the_build(self):
        self.assert_refused("probe_missing_include", "sort")

    @unittest.skipUnless(LIBCXX or WINDOWS, "in libstdc++ the iterator of std::array is a pointer")
    def test_array_iterator_taken_for_a_pointer_stops_the_build(self):
        self.assert_refused("probe_array_iterator")


if __name__ == "__main__":
    unittest.main()
