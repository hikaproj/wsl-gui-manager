#!/usr/bin/env python3
"""Validate the MSIX manifest and logo assets (runs on Linux and Windows).

Checks:
  - packaging/msix/AppxManifest.xml is well-formed XML
  - Identity Version matches VERSION (four-part version corresponding to VERSION)
  - Publisher is CN=Hikaproj, runFullTrust capability present
  - 8 Resource languages present
  - every referenced asset exists with the exact expected pixel size
"""
import os
import re
import sys
import xml.etree.ElementTree as ET

from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
MANIFEST = os.path.join(ROOT, "packaging", "msix", "AppxManifest.xml")
ASSETS = os.path.join(ROOT, "packaging", "msix", "Assets")

EXPECTED = {
    "StoreLogo.png": (50, 50),
    "Square44x44Logo.png": (44, 44),
    "Square44x44Logo.targetsize-24_altform-unplated.png": (24, 24),
    "Square44x44Logo.targetsize-48_altform-unplated.png": (48, 48),
    "Square150x150Logo.png": (150, 150),
    "Square310x310Logo.png": (310, 310),
    "Wide310x150Logo.png": (310, 150),
    "SplashScreen.png": (620, 300),
}


def main():
    errors = []
    version = open(os.path.join(ROOT, "VERSION"), encoding="utf-8").read().strip()
    expected_msix_version = version + ".0"

    if not os.path.exists(MANIFEST):
        print("missing", MANIFEST)
        return 1
    text = open(MANIFEST, encoding="utf-8").read()
    try:
        tree = ET.fromstring(text)
    except ET.ParseError as exc:
        print("invalid AppxManifest.xml:", exc)
        return 1

    ns = {
        "f": "http://schemas.microsoft.com/appx/manifest/foundation/windows10",
        "uap": "http://schemas.microsoft.com/appx/manifest/uap/windows10",
        "rescap": "http://schemas.microsoft.com/appx/manifest/foundation/windows10/restrictedcapabilities",
    }
    ident = tree.find("f:Identity", ns)
    if ident is None:
        errors.append("Identity element missing")
    else:
        if ident.attrib.get("Version") != expected_msix_version:
            errors.append("Identity Version %r != %r" % (ident.attrib.get("Version"), expected_msix_version))
        if ident.attrib.get("Publisher") != "CN=Hikaproj":
            errors.append("Identity Publisher unexpected: %r" % ident.attrib.get("Publisher"))
        if ident.attrib.get("ProcessorArchitecture") != "x64":
            errors.append("ProcessorArchitecture is not x64")

    caps = tree.findall(".//rescap:Capability", ns)
    if not any(c.attrib.get("Name") == "runFullTrust" for c in caps):
        errors.append("runFullTrust capability missing")

    langs = [r.attrib.get("Language") for r in tree.findall("f:Resources/f:Resource", ns)]
    expected_langs = {"ja", "en", "zh-CN", "zh-TW", "ko", "es", "fr", "de"}
    if set(langs) != expected_langs or len(langs) != 8:
        errors.append("Resource languages mismatch: %r" % langs)

    app = tree.find("f:Applications/f:Application", ns)
    if app is None:
        errors.append("Application element missing")
    else:
        if app.attrib.get("Executable") != "WSL-GUI-Manager.exe":
            errors.append("Unexpected Executable: %r" % app.attrib.get("Executable"))
        if app.attrib.get("EntryPoint") != "Windows.FullTrustApplication":
            errors.append("EntryPoint must be Windows.FullTrustApplication")

    # Referenced assets in manifest (Assets\Name.png)
    referenced = set(re.findall(r"Assets[\\/]([A-Za-z0-9_.\-]+\.png)", text))
    for name in sorted(referenced):
        if name not in EXPECTED:
            errors.append("unexpected asset referenced by manifest: %s" % name)

    for name, size in sorted(EXPECTED.items()):
        path = os.path.join(ASSETS, name)
        if not os.path.exists(path):
            errors.append("missing asset %s" % name)
            continue
        with Image.open(path) as im:
            if im.size != size:
                errors.append("%s size %r != %r" % (name, im.size, size))
        if name not in referenced and name not in (
            "Square44x44Logo.targetsize-24_altform-unplated.png",
            "Square44x44Logo.targetsize-48_altform-unplated.png",
        ):
            errors.append("asset not referenced by manifest: %s" % name)

    if errors:
        for e in errors:
            print("MSIX CHECK FAILED:", e)
        return 1
    print("MSIX assets OK: manifest %s, %d assets, 8 languages" % (expected_msix_version, len(EXPECTED)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
