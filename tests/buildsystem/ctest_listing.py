"""The tests of this build folder as ctest knows them, for the checks of how they are registered."""
import json
import os
import subprocess
from pathlib import Path


class Test:
    """One ctest case: its command, and its properties by name."""

    def __init__(self, listed):
        self.name = listed["name"]
        self.command = listed.get("command", [])
        self.program = Path(self.command[0]).stem if self.command else ""
        self.properties = {p["name"]: p["value"] for p in listed.get("properties", [])}
        self.environment = dict(one.split("=", 1) for one in self.properties.get("ENVIRONMENT", []))

    @property
    def runs_alone(self):
        return bool(self.properties.get("RUN_SERIAL"))

    @property
    def draws_alone(self):
        """No other test that draws runs beside it."""
        locks = [one if isinstance(one, str) else one.get("name") for one in self.properties.get("RESOURCE_LOCK", [])]
        return self.runs_alone or "graphics" in locks


def tests_of_this_build():
    listing = subprocess.run([os.environ["CTEST"], "--test-dir", os.environ["BUILD_DIR"], "-C", os.environ.get("CONFIG") or "Debug",
                              "--show-only=json-v1"], check=True, capture_output=True, text=True).stdout
    return [Test(one) for one in json.loads(listing)["tests"]]
