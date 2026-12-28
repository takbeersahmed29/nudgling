"""PlatformIO helper: builds examples/<custom_example>/<custom_example>.ino.

PlatformIO only converts .ino files that sit directly in src_dir. The examples live in
examples/ so the Arduino IDE can find them, so this wraps the chosen sketch in a .cpp file.
"""
import os

Import("env")  # noqa: F821  (provided by PlatformIO)

name = env.GetProjectOption("custom_example")  # noqa: F821
folder = os.path.join(env.subst("$PROJECT_DIR"), "examples", name)  # noqa: F821
wrapper_dir = os.path.join(env.subst("$BUILD_DIR"), "example")  # noqa: F821
wrapper = os.path.join(wrapper_dir, name + ".cpp")
text = '#include <Arduino.h>\n#include "%s"\n' % os.path.join(folder, name + ".ino").replace("\\", "/")

os.makedirs(wrapper_dir, exist_ok=True)
if not os.path.exists(wrapper) or open(wrapper).read() != text:
    with open(wrapper, "w") as f:
        f.write(text)

# Adding it to the source filter, rather than as a separate object, gives it the include paths
# of the libraries that PlatformIO finds.
rel = os.path.relpath(wrapper_dir, env.subst("$PROJECT_SRC_DIR")).replace("\\", "/")  # noqa: F821
base = env.GetProjectOption("build_src_filter", None) or ["+<*>"]  # noqa: F821
env.Replace(SRC_FILTER=list(base) + ["+<%s/>" % rel])  # noqa: F821
env.Append(CPPPATH=[folder])  # noqa: F821
