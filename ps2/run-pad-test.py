"""Run the real menu with two virtual pads and a disposable save directory."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory(prefix="deluxe-pad-") as folder:
    shutil.copyfile(sys.argv[2], Path(folder, "ISLAND.NES"))
    subprocess.run([Path(sys.argv[1]).resolve()], cwd=folder, check=True, timeout=120)
