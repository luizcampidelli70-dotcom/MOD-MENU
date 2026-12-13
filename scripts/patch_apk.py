import argparse
import os
import re
import shutil
import xml.etree.ElementTree as ET

ANDROID_NS = "http://schemas.android.com/apk/res/android"
ET.register_namespace("android", ANDROID_NS)

def patch_manifest(manifest_path, new_pkg, new_label):
    tree = ET.parse(manifest_path)
    root = tree.getroot()
    old_pkg = root.attrib.get("package", "")
    if new_pkg and old_pkg:
        root.attrib["package"] = new_pkg

    # Add SYSTEM_ALERT_WINDOW permission if not present
    perm_name = "android.permission.SYSTEM_ALERT_WINDOW"
    has_perm = any(
        el.attrib.get(f"{{{ANDROID_NS}}}name") == perm_name
        for el in root.findall("uses-permission")
    )
    if not has_perm:
        perm_el = ET.Element("uses-permission")
        perm_el.attrib[f"{{{ANDROID_NS}}}name"] = perm_name
        root.insert(0, perm_el)

    app = root.find("application")
    if app is not None:
        if new_label:
            app.attrib[f"{{{ANDROID_NS}}}label"] = new_label
        app.attrib[f"{{{ANDROID_NS}}}icon"] = "@mipmap/goose_mod_icon"
        app.attrib[f"{{{ANDROID_NS}}}roundIcon"] = "@mipmap/goose_mod_icon"

        # Update provider authorities if cloned
        if new_pkg and old_pkg:
            for prov in app.findall("provider"):
                auth = prov.attrib.get(f"{{{ANDROID_NS}}}authorities", "")
                if old_pkg in auth:
                    prov.attrib[f"{{{ANDROID_NS}}}authorities"] = auth.replace(old_pkg, new_pkg)

        # Update main activity label if set
        for act in app.findall("activity"):
            if f"{{{ANDROID_NS}}}label" in act.attrib and new_label:
                act.attrib[f"{{{ANDROID_NS}}}label"] = new_label

    tree.write(manifest_path, encoding="utf-8", xml_declaration=True)
    print(f"Patched AndroidManifest.xml (package={new_pkg}, label={new_label})")

def patch_smali(decoded_dir):
    target_rel = os.path.join("com", "dalmac", "untitledgooseport", "UnityPlayerActivity.smali")
    smali_path = None
    for entry in sorted(os.listdir(decoded_dir)):
        if entry.startswith("smali"):
            cand = os.path.join(decoded_dir, entry, target_rel)
            if os.path.exists(cand):
                smali_path = cand
                break

    if not smali_path:
        raise FileNotFoundError(f"Could not find {target_rel} in {decoded_dir}")

    with open(smali_path, "r", encoding="utf-8") as f:
        text = f.read()

    inject_line = "    invoke-static {p0}, Lcom/goosemod/MenuService;->Start(Landroid/app/Activity;)V"
    if inject_line in text:
        print("Smali already patched.")
        return

    pattern = re.compile(
        r"(\.method[^\n]*onCreate\(Landroid/os/Bundle;\)V.*?invoke-super\s+\{[^}]+\},[^\n]+\n)",
        re.DOTALL
    )
    m = pattern.search(text)
    if not m:
        raise RuntimeError("Could not find onCreate/invoke-super in UnityPlayerActivity.smali")

    new_text = text[:m.end()] + inject_line + "\n" + text[m.end():]
    with open(smali_path, "w", encoding="utf-8") as f:
        f.write(new_text)
    print(f"Injected MenuService.Start into {smali_path}")

def copy_libs_and_icon(decoded_dir, mod_dir, icon_path):
    for abi in ("arm64-v8a", "armeabi-v7a"):
        src = os.path.join(mod_dir, "lib", abi, "libGooseModMenu.so")
        dst_dir = os.path.join(decoded_dir, "lib", abi)
        if os.path.exists(src) and os.path.isdir(dst_dir):
            shutil.copy2(src, os.path.join(dst_dir, "libGooseModMenu.so"))
            print(f"Copied libGooseModMenu.so to {dst_dir}")

    for mip in ("mipmap-xxxhdpi", "mipmap-xxhdpi", "mipmap-xhdpi"):
        dst_dir = os.path.join(decoded_dir, "res", mip)
        os.makedirs(dst_dir, exist_ok=True)
        shutil.copy2(icon_path, os.path.join(dst_dir, "goose_mod_icon.png"))
    print("Copied custom icon to mipmap folders.")

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--decoded", required=True)
    ap.add_argument("--mod-dir", required=True)
    ap.add_argument("--icon", required=True)
    ap.add_argument("--package", required=True)
    ap.add_argument("--label", required=True)
    args = ap.parse_args()

    patch_manifest(os.path.join(args.decoded, "AndroidManifest.xml"), args.package, args.label)
    patch_smali(args.decoded)
    copy_libs_and_icon(args.decoded, args.mod_dir, args.icon)

if __name__ == "__main__":
    main()
