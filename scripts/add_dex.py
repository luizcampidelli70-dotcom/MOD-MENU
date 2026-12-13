import sys
import zipfile

unsigned_apk = sys.argv[1]
new_dex = sys.argv[2]
out_apk = sys.argv[3]

with zipfile.ZipFile(unsigned_apk, "r") as zin:
    names = set(zin.namelist())
    idx = 2
    while f"classes{idx}.dex" in names:
        idx += 1
    target_dex_name = f"classes{idx}.dex"
    print(f"Adding MenuService dex as {target_dex_name}")

    with zipfile.ZipFile(out_apk, "w") as zout:
        for item in zin.infolist():
            data = zin.read(item.filename)
            zout.writestr(item, data)
        with open(new_dex, "rb") as f:
            zout.writestr(target_dex_name, f.read(), compress_type=zipfile.ZIP_DEFLATED)
