from pathlib import Path
import hashlib
import json
import platform
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
expected = json.loads((root / '.github/expected-build-inputs.json').read_text())
for name, digest in expected.items():
    assert hashlib.sha256((root / name).read_bytes()).hexdigest() == digest, name
info = (root / 'data/v8/BUILD_INFO.txt').read_text()
assert 'V8_VERSION=15.0.245.19' in info, info
assert 'V8_COMMIT=209c9cea0db17d8caf23e9d2c7de08c351609744' in info, info
assert 'PLATFORM=windows_x86_64' in info, info
assert (root / 'data/v8/lib/v8_monolith.lib').is_file()
assert (root / 'data/v8/lib/libc++.lib').is_file()
assert sys.version_info[:2] in {(3, 11), (3, 12)}
assert platform.machine().lower() == 'amd64'
result = {'commit': subprocess.check_output(['git', 'rev-parse', 'HEAD']).decode().strip(),
          'tree': subprocess.check_output(['git', 'rev-parse', 'HEAD^{tree}']).decode().strip(),
          'python': sys.version, 'platform': platform.platform(), 'v8_build_info': info,
          'verified_build_inputs': expected}
(root / 'data/windows-build-input-verification.json').write_text(json.dumps(result, indent=2) + '\n')
print('Verified', len(expected), 'build inputs against the macOS liv8 0.0.2 manifest')
print(info)
