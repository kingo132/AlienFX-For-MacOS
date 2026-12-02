#!/bin/zsh
set -euo pipefail
cd "${0:A:h}"
: "${AFX_KERNEL_SDK:?Set AFX_KERNEL_SDK to a MacKernelSDK checkout}"
xcodegen generate
# XcodeGen does not model kernel extensions; Xcode does.
python3 - <<'PYCODE'
from pathlib import Path
p = Path('A51mTouchpadLight.xcodeproj/project.pbxproj')
s = p.read_text()
assert s.count('com.apple.product-type.bundle') == 1
p.write_text(s.replace('com.apple.product-type.bundle', 'com.apple.product-type.kernel-extension'))
PYCODE
xcodebuild -project A51mTouchpadLight.xcodeproj -target A51mTouchpadLight \
  -configuration Release AFX_KERNEL_SDK="$AFX_KERNEL_SDK" \
  CONFIGURATION_BUILD_DIR="$PWD/../../build/TouchpadLight" build
