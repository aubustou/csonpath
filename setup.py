import platform
import os
import sys
from setuptools import setup, Extension

# Force MinGW compiler on Windows
if platform.system() == "Windows":
    # Set compiler before importing distutils
    os.environ["CC"] = "gcc"
    os.environ["CXX"] = "g++"
    # Override distutils to use MinGW
    from distutils.cygwinccompiler import Mingw32CCompiler
    from distutils import sysconfig
    sysconfig.get_config_vars()["CC"] = "gcc"
    sysconfig.get_config_vars()["CXX"] = "g++"

# Base sources
sources = ["csonpath_python.c"]

# On Windows, include tiny_regex.c for regex support
if platform.system() == "Windows":
    sources.append("tiny_regex.c")

extension = Extension(
    "csonpath",
    sources=sources,
    extra_compile_args=["-O2", "-std=c11"],
)

setup(
    ext_modules=[extension],
)
