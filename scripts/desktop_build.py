"""PlatformIO/SCons settings for the desktop executable and its tests."""

import os
import shutil
import sys

Import("env")

TESTING = "__test" in COMMAND_LINE_TARGETS
OUTPUT_DIR = os.path.join(env.subst("$PROJECT_DIR"), "dist")

if sys.platform == "win32":
    env.Append(LIBS=["ws2_32"])
    # Ship an executable without MinGW runtime DLL dependencies.
    env.Append(LINKFLAGS=["-static"])


def copy_to_output_dir(target, source, env):
    """Copy the linked program to dist/ after every relink."""
    program = target[0].get_abspath()
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    destination = os.path.join(OUTPUT_DIR, os.path.basename(program))
    shutil.copy2(program, destination)
    project = env.subst("$PROJECT_DIR")
    print("Copied to " + os.path.relpath(destination, project))


# Unit test runs build into the same folder; keep their binary named
# "program" and out of dist/, so they never replace the real one.
if not TESTING:
    env.Replace(PROGNAME="auto-artnet")
    env.AddPostAction("$PROGPATH", copy_to_output_dir)
