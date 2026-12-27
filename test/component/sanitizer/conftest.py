"""The component scenario of a build with a sanitizer (REQ_FORMAT_build_001): the repository is configured once more in a
folder of the scenario, with the compiler and the settings of its own build and VIGINE_SANITIZER beside them."""
import os
import pathlib
import re
import subprocess

import pytest
from pytest_bdd import given, parsers, then, when
from vigine_teststeps import network

CONFIGURE_WAIT = 300
BUILD_WAIT = 1800
RUN_WAIT = 120
SAME_AS_THE_BUILD = ("CMAKE_C_COMPILER", "CMAKE_CXX_COMPILER", "CMAKE_MAKE_PROGRAM", "CMAKE_PREFIX_PATH",
                     "CMAKE_TOOLCHAIN_FILE", "CMAKE_EXE_LINKER_FLAGS", "CMAKE_SHARED_LINKER_FLAGS",
                     "CMAKE_MODULE_LINKER_FLAGS", "CMAKE_CXX_STANDARD", "BUILD_SHARED_LIBS", "Python3_EXECUTABLE")
LIBRARIES = ("VigineFormat.dll", "libVigineFormat*.dylib", "libVigineFormat*.so*")


def run(words, seconds, **more):
    done = subprocess.run([str(word) for word in words], capture_output=True, text=True, errors="replace",
                          timeout=seconds, check=False, **more)
    return done.returncode, done.stdout + done.stderr


def cache_of(repository):
    """The names and values of the CMakeCache.txt of build/debug, else of build/release."""
    for kind in ("debug", "release"):
        cache = repository / "build" / kind / "CMakeCache.txt"
        if cache.is_file():
            break
    else:
        pytest.fail(f"no build/debug or build/release in {repository}: build the tree first")
    text = cache.read_text(encoding="utf-8", errors="replace")
    return dict(re.findall(r"^([A-Za-z0-9_]+):[A-Z]+=(.*)$", text, re.MULTILINE))


@given(parsers.parse('the repository configured in a folder of its own with the sanitizer "{sanitizer}"'))
def configured_with(world, driver, tmp_path, sanitizer):
    cache = cache_of(driver.repository)
    world["cache"], world["folder"] = cache, tmp_path / "build"
    same = [f"-D{name}={cache[name]}" for name in SAME_AS_THE_BUILD if cache.get(name)]
    code, output = run([cache["CMAKE_COMMAND"], "-S", driver.repository, "-B", world["folder"], "-G", "Ninja",
                        "-DCMAKE_BUILD_TYPE=Debug", *same, f"-DVIGINE_SANITIZER={sanitizer}"], CONFIGURE_WAIT)
    assert code == 0, f"the repository does not configure with the sanitizer {sanitizer}: {output[-1500:]}"


@when("the library and its uses program are built there")
def built_there(world):
    code, output = run([world["cache"]["CMAKE_COMMAND"], "--build", world["folder"], "--target", "vigineformat_uses"],
                       BUILD_WAIT)
    assert code == 0, f"the build with the sanitizer fails: {output[-1500:]}"


@then("the library calls the address sanitizer")
def library_calls_it(world):
    files = [file for name in LIBRARIES for file in world["folder"].rglob(name) if file.is_file()]
    assert files, f"no library of VigineFormat in {world['folder']}"
    without = [file.name for file in files if b"__asan_report_load" not in file.read_bytes()]
    assert not without, f"built with VIGINE_SANITIZER=asan and without the address sanitizer: {without}"


@then("the uses program answers as a program of the address sanitizer")
def program_answers(world):
    program = next(file for file in world["folder"].rglob("vigineformat_uses*") if file.suffix in ("", ".exe") and file.is_file())
    environment = network.environment_beside(ASAN_OPTIONS="help=1")
    if os.name == "nt":  # the sanitizer's own library lies with the compiler
        compiler = pathlib.Path(world["cache"]["CMAKE_CXX_COMPILER"])
        runtimes = [str(folder) for folder in compiler.parent.parent.glob("lib/clang/*/lib/windows")]
        environment["PATH"] = os.pathsep.join([*runtimes, str(compiler.parent), environment["PATH"]])
    code, output = run([program, "read"], RUN_WAIT, env=environment)
    assert "Available flags for AddressSanitizer" in output, f"no address sanitizer in the program: {code} {output[-600:]}"
    assert code == 0, f"the program ended with {code}: {output[-600:]}"
