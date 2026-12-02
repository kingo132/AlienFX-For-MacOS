#!/bin/zsh
set -euo pipefail
cd "${0:A:h:h}"
mkdir -p build/tests
clang++ -std=c++14 tests/ec-notify.cpp -o build/tests/ec-notify
build/tests/ec-notify
clang -fobjc-arc -fmodules tests/touchpad-policy.m AlienFxTest/ScreenStateObserver.m \
  -framework Cocoa -framework IOKit -framework ApplicationServices -framework Carbon \
  -framework ServiceManagement -o build/tests/touchpad-policy
build/tests/touchpad-policy
clang++ -std=c++17 tests/brightness-packets.cpp AlienFxTest/AlienFX_SDK.cpp \
  -framework IOKit -framework CoreFoundation -o build/tests/brightness-packets
build/tests/brightness-packets
if command -v iasl >/dev/null && command -v acpiexec >/dev/null; then
  iasl -p build/tests/SSDT-AFXKEY efi/SSDT-AFXKEY.dsl
  iasl -p build/tests/acpi-fixture tests/acpi-fixture.dsl
  acpiexec -b 'osi install Darwin; execute TST0 3; execute TST0 4; execute TST0 6' \
    build/tests/acpi-fixture.aml build/tests/SSDT-AFXKEY.aml >build/tests/acpi-darwin.log 2>&1
  acpiexec -b 'execute TST0 3' build/tests/acpi-fixture.aml build/tests/SSDT-AFXKEY.aml >build/tests/acpi-other.log 2>&1
  python3 - <<'PY'
from pathlib import Path
import re
s=Path('build/tests/acpi-darwin.log').read_text()
assert re.findall(r'Value 0x([0-9A-Fa-f]+)',s)==['477','475','474'],s
assert re.findall(r'\[Integer\] = (\w+)',s)==['0000000000000001','0000000000000002','0000000000000003'],s
assert not re.search(r'AE_[A-Z_]+',s),s
s=Path('build/tests/acpi-other.log').read_text()
assert 'Received a Device Notify' not in s and '[Integer] = 0000000000000001' in s,s
assert not re.search(r'AE_[A-Z_]+',s),s
print('PASS production SSDT: Darwin notifications, original handler exactly once, other OS forwards no keys')
PY
fi
