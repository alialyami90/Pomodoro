# PlatformIO extra script for env:native: build the unit tests with AddressSanitizer
# and UndefinedBehaviorSanitizer (review F22). Undefined behaviour stops the run.
Import("env")  # noqa: F821

flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=undefined", "-fno-omit-frame-pointer"]
env.Append(CCFLAGS=flags, LINKFLAGS=flags)  # noqa: F821
