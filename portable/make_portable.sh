#!/bin/bash
# Builds the folder  dist/SkyDesk  that can be zipped and given to a computer with nothing installed.
# Run it in the "MSYS2 UCRT64" window, inside the project folder:
#     cd /c/Projects/SkyDesk        (your own path)
#     bash portable/make_portable.sh
set -e
cd "$(dirname "$0")/.."

EXE=build/skydesk.exe
if [ ! -f "$EXE" ]; then
    echo "build/skydesk.exe not found. In VS Code choose the preset 'MSYS2 UCRT64 - Release' and press F7 first."
    exit 1
fi

OUT=dist/SkyDesk
rm -rf dist
mkdir -p "$OUT/certs" "$OUT/database" "$OUT/vcredist" "$OUT/docs" "$OUT/mariadb"

echo "1/6 program"
cp "$EXE" "$OUT/"

echo "2/6 libraries the program needs (DLL files)"
ldd "$EXE" | awk '/ucrt64/ {print $3}' | sort -u | while read -r f; do cp -f "$f" "$OUT/"; done

echo "3/6 pictures, sounds, fonts, video"
cp -r assets "$OUT/"

echo "4/6 database script + certificates"
cp database/skydesk_schema.sql database/demo_account.sql "$OUT/database/"
cp /ucrt64/etc/ssl/certs/ca-bundle.crt "$OUT/certs/"

echo "5/6 settings (database port 3307, certificate path inside the folder)"
sed -e 's/"port": 3306/"port": 3307/' \
    -e 's#C:/msys64/ucrt64/etc/ssl/certs/ca-bundle.crt#certs/ca-bundle.crt#g' \
    config.json > "$OUT/config.json"
cp portable/Start_SkyDesk.bat "$OUT/"
cp docs/PORTABLE_PACKAGE.md "$OUT/docs/"

echo "6/6 Microsoft runtime files needed by MariaDB"
SYS="$(cygpath -u "$SYSTEMROOT")/System32"
for f in vcruntime140 vcruntime140_1 msvcp140; do
    cp -f "$SYS/$f.dll" "$OUT/vcredist/" || echo "WARNING: $f.dll not found on this computer"
done

cat > "$OUT/mariadb/PUT_MARIADB_HERE.txt" <<'EOF'
Copy the CONTENTS of the portable MariaDB ZIP into this folder,
so that this file exists:   mariadb\bin\mariadbd.exe
(Download: mariadb.org/download - Windows, x86_64, package type ZIP.)
EOF

echo
echo "Done: $OUT"
echo "Next: copy the MariaDB ZIP contents into $OUT/mariadb  (see docs/PORTABLE_PACKAGE.md)"
