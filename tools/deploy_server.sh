#!/usr/bin/env bash
# Deploy gtcore DLL + CEF Entry_core.js to the Windows test server over SSH.
# Usage: DLL_NAME=gtcore.dll tools/deploy_server.sh
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KEY="${KEY:-$HOME/.ssh/id_ed25519}"
HOST="${HOST:-Administrator@150.241.69.198}"
DLL_NAME="${DLL_NAME:-gtcore.dll}"
SSH_OPTS=(-i "$KEY" -o IdentitiesOnly=yes -o StrictHostKeyChecking=no
          -o UserKnownHostsFile=/home/agent/.ssh/known_hosts -o ConnectTimeout=15)
SSH=(ssh "${SSH_OPTS[@]}")
SCP=(scp "${SSH_OPTS[@]}")

echo "[1/4] upload $DLL_NAME"
"${SCP[@]}" "$ROOT/dist/gtcore.dll" "$HOST:C:/GreenTechRP/$DLL_NAME"

echo "[2/4] upload Entry_core.js (game UI + backup)"
"${SCP[@]}" "$ROOT/cef/Entry_core.js" \
    "$HOST:C:/GreenTechRP/resources/game/greentech/cef/assets/ui/Entry_core.js"
"${SCP[@]}" "$ROOT/cef/Entry_core.js" "$HOST:C:/GreenTechRP/Entry_core.js"

echo "[3/4] set AppInit_DLLs -> C:\\GreenTechRP\\$DLL_NAME"
PS=$(cat <<EOF
\$k = 'HKLM:\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Windows'
Set-ItemProperty -Path \$k -Name AppInit_DLLs -Value 'C:\\GreenTechRP\\$DLL_NAME'
Set-ItemProperty -Path \$k -Name LoadAppInit_DLLs -Value 1 -Type DWord
Set-ItemProperty -Path \$k -Name RequireSignedAppInit_DLLs -Value 0 -Type DWord
Get-ItemProperty -Path \$k | Format-List AppInit_DLLs,LoadAppInit_DLLs,RequireSignedAppInit_DLLs
EOF
)
ENC=$(printf '%s' "$PS" | iconv -f UTF-8 -t UTF-16LE | base64 -w0)
"${SSH[@]}" "$HOST" powershell -NoProfile -NonInteractive -EncodedCommand "$ENC"

echo "[4/4] verify server checksum"
"${SSH[@]}" "$HOST" "cmd /c certutil -hashfile C:\\GreenTechRP\\$DLL_NAME MD5 | findstr /v :"
echo "local: $(md5sum "$ROOT/dist/gtcore.dll" | cut -d' ' -f1)"
