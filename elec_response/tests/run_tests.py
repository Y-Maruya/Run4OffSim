#!/usr/bin/env python3
from pathlib import Path
import shlex
import os
import subprocess
import sys
import tempfile
base=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as td:
    binary=Path(td)/'test_response'
    subprocess.run(shlex.split(os.environ.get('CXX','g++'))+['-std=c++17','-O2','-Wall','-Wextra','-pedantic',str(base/'tests/test_response.cpp'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
subprocess.run([sys.executable,str(base/'tests/test_config.py')],check=True)
