"""POFOLIB MAME tests on POFOTEST (fixtures from the plugin: mame,
artifacts, run_dir, smartcable).

Build variants are POFOLIB's own: every program exists as <NAME>.COM
(default convention) and <NAME>C.COM (-C-c -C-f). The `variant` fixture
runs each test using com/run_com for both, with base names in the tests."""

import pytest

from pofotest.mame.run import Runner

pytest_plugins = ["pofotest.pytest_plugin"]

SUFFIX = {"DEF": "", "CC": "C"}


class VariantRunner(Runner):
    """Runner that appends the variant's suffix to base program names."""

    def __init__(self, m, artifacts, variant):
        super().__init__(m, artifacts)
        self.variant = variant
        self.suffix = SUFFIX[variant]

    def start(self, name):
        super().start(name + self.suffix)

    def finish(self, name=None, check_begin=True, timeout=15.0):
        return super().finish(name + self.suffix if name else None, check_begin, timeout)


@pytest.fixture(params=list(SUFFIX))
def variant(request):
    return request.param


@pytest.fixture
def com(mame, artifacts, variant, request):
    """VariantRunner for the test's variant, at an empty DOS prompt.
    Emulation runs unthrottled (POFOTEST resets real speed before each
    test), except for smartcable tests: the host peer works in wall-clock
    time against the ROM's sync window."""
    if "smartcable" not in request.fixturenames:
        mame.throttle(False)
    r = VariantRunner(mame, artifacts, variant)
    try:
        r.ensure_prompt()
    except RuntimeError as e:
        pytest.exit(f"MAME session wedged: {e}", returncode=2)
    return r


@pytest.fixture
def run_com(com):
    """run_com("TTINY") -> rows between BEGIN and END."""
    return com.run
