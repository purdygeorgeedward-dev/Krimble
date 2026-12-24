#!/usr/bin/env bash
# Bootstrap the exact original KDE Android packages from our verified release.
set -euo pipefail
ROOT="${GITHUB_WORKSPACE:?}"
RELEASE=https://github.com/purdygeorgeedward-dev/Krimble/releases/download/deps-android-arm64-v8a-2026-12-24
ASSETS="${RUNNER_TEMP:?}/krimble-bootstrap-assets"
mkdir -p "$ASSETS" "$ROOT/cache"
cd "$ASSETS"
for f in krimble-deps-android-arm64-v8a.tar.zst krita-deps-management.bundle krita-ci-utilities.bundle; do
  curl --fail --location --retry 3 --connect-timeout 30 --output "$f" "$RELEASE/$f"
done
# Pin the release bytes independently of the mutable GitHub release metadata.
sha256sum --check <<'SHA256'
fc3a2f0a4c5e8b5191460036db8fcd1c81abd287c07d935ee4bc936ce5485bac  krimble-deps-android-arm64-v8a.tar.zst
175b81fb0fad364765e4cd6b5943852c35cada03864901a8c607c81f6c666bab  krita-deps-management.bundle
20de48ab59ba82fff305f89d4b8a92dd45cf41398fccd708aa0821210cfd517b  krita-ci-utilities.bundle
SHA256
tar --zstd -xf krimble-deps-android-arm64-v8a.tar.zst -C "$ROOT/cache"
(cd "$ROOT/cache"; sha256sum -c SHA256SUMS; test "$(wc -l < SHA256SUMS)" -eq 124; test "$(find . -maxdepth 1 -name 'ext_*-master.tar' | wc -l)" -eq 62; test "$(find . -maxdepth 1 -name 'ext_*-master.json' | wc -l)" -eq 62)
git clone --branch master "$ASSETS/krita-deps-management.bundle" "$ROOT/krita-deps-management"
git clone --branch master "$ASSETS/krita-ci-utilities.bundle" "$ROOT/krita-deps-management/ci-utilities"
test "$(git -C "$ROOT/krita-deps-management" rev-parse HEAD)" = 3e9eb8a143c114aa33520421a67c8edfeef649ee
test "$(git -C "$ROOT/krita-deps-management/ci-utilities" rev-parse HEAD)" = b591f0ef834d061329707e8841b97ff6a0b3c48b
# The upstream registry contacts KDE even on a complete cache hit. In offline
# mode, preserve its local package scan and fail closed on missing dependencies.
python3 - "$ROOT/krita-deps-management/ci-utilities/components/Package.py" <<'PY'
from pathlib import Path
import sys
p = Path(sys.argv[1])
s = p.read_text()
marker = "        # Now we reach out to the remote registry..."
assert s.count(marker) == 1, "Pinned KDE resolver marker changed"
patch = """        if os.environ.get('KRIMBLE_LOCAL_DEPS_ONLY') == '1':
            self.remoteRegistry = None
            os.environ['KDECI_ALLOW_PACKAGE_OVERRIDE_BY_CACHE'] = '1'
            return

"""
p.write_text(s.replace(marker, patch + marker, 1))
PY
echo "Verified 62 local packages and pinned KDE build tools; the package resolver is configured for explicit local-only use."
