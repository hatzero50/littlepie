"""Build one offline Ubuntu launcher from the current working tree."""
import base64
import hashlib
import io
import tarfile
from pathlib import Path

archive = io.BytesIO()
with tarfile.open(fileobj=archive, mode="w:gz") as tar:
    tar.add("build8.sh")
    tar.add("studio8_oled", filter=lambda t: t if t.isdir() or
            (t.isfile() and Path(t.name).suffix in {".h", ".c", ".inc", ".gn", ".txt"}) else None)
data = archive.getvalue()
script = b"""#!/usr/bin/env bash
set -eo pipefail
dir=$(mktemp -d "$HOME/nine-local-XXXXXXXX")
cd "$dir"
base64 -d > eight.tar.gz <<'END_EIGHT'
""" + base64.encodebytes(data) + b"""END_EIGHT
echo '""" + hashlib.sha256(data).hexdigest().encode() + b"""  eight.tar.gz' | sha256sum -c -
tar xzf eight.tar.gz
bash build8.sh
if [ -d /mnt/hgfs/BearPiOut ] && [ -w /mnt/hgfs/BearPiOut ]; then
    cp -R "$dir"/BearPiOut/nine-* /mnt/hgfs/BearPiOut/ || echo "Use manual copy"
fi
echo "Output directory: $dir/BearPiOut"
"""
Path("nine-local.sh").write_bytes(script)
