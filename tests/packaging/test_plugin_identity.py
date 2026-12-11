"""Built-bundle identity: the studio name shown in hosts, the bundle id, and the VST3 class IDs that saved projects
resolve by. The class IDs must never change (they derive from PLUGIN_MANUFACTURER_CODE Nvin / PLUGIN_CODE Nvi1).
Run after a release build: python3 -I tests/packaging/test_plugin_identity.py [path/to/NovaInsert.vst3]
Bundle: the argument, else $NI_BUNDLE, else the newest NovaInsert.vst3 of any build tree under the repo (build-release, build-release-*, ...)."""
import os, pathlib, plistlib, re, sys, unittest
ROOT = pathlib.Path(__file__).resolve().parents[2]
BUNDLE = pathlib.Path(os.environ["NI_BUNDLE"]) if os.environ.get("NI_BUNDLE") else None   # None: found by find_bundle()
# since 1.5.1 the update check (src/plugin/update_check.hpp, update_fetch_win.cpp) embeds the GitHub account in exactly these URL forms;
# they are the only place the account name may appear in the bundle. Anything else (vendor, metadata, copyright, paths) must not carry it.
OLD_NAME = b"aftec1570"
ALLOWED = [b"github.com/aftec1570/novainsert", b"api.github.com/repos/aftec1570/novainsert"]
ALLOWED += [a.decode().encode("utf-16-le") for a in ALLOWED]   # the Windows build keeps its URLs as wide strings

def find_bundle():
    """The VST3 to test: BUNDLE (argument / NI_BUNDLE), else the newest */src/NovaInsert_artefacts/*/VST3/NovaInsert.vst3 below the repo root."""
    if BUNDLE is not None:
        if not BUNDLE.is_dir(): raise FileNotFoundError(f"bundle not found: {BUNDLE} (given as argument / NI_BUNDLE)")
        return BUNDLE
    found = sorted(ROOT.glob("build*/src/NovaInsert_artefacts/*/VST3/NovaInsert.vst3"), key=lambda q: q.stat().st_mtime)
    if not found: raise FileNotFoundError(f"no NovaInsert.vst3 found under {ROOT}/build*/src/NovaInsert_artefacts/*/VST3/: build one, or pass the path / set NI_BUNDLE")
    return found[-1]

def without_allowed(data):
    for a in ALLOWED: data = data.replace(a, b"")
    return data
VENDOR, BUNDLE_ID = "Hillside Studios", "com.hillsidestudios.NovaInsert"
VERSION = re.search(r'kVersion = "([^"]+)"', (ROOT / "src/engine/version.hpp").read_text()).group(1)
CIDS = {"ABCDEF019182FAEB4E76696E4E766931", "ABCDEF011234ABCD4E76696E4E766931"}   # shipped since v0.1.0 – never change

class PluginIdentity(unittest.TestCase):
    def setUp(self):
        self.bundle = find_bundle()
        self.info = (self.bundle / "Contents/Resources/moduleinfo.json").read_text()   # JSON5 (trailing commas): read by regex
    def test_vendor_is_the_studio(self):
        self.assertEqual(set(re.findall(r'"Vendor": "([^"]*)"', self.info)), {VENDOR})
    def test_bundle_identifier(self):
        with open(self.bundle / "Contents/Info.plist", "rb") as f: self.assertEqual(plistlib.load(f)["CFBundleIdentifier"], BUNDLE_ID)
    def test_bundle_version_is_the_release_version(self):
        self.assertEqual(VERSION, "1.5.3")
        num = re.match(r"[0-9.]+", VERSION).group(0).rstrip(".")   # a pre-release ("1.4beta") keeps the numeric CMake version
        with open(self.bundle / "Contents/Info.plist", "rb") as f: info = plistlib.load(f)
        for v in (info["CFBundleShortVersionString"], info["CFBundleVersion"]): self.assertTrue(v.startswith(num), v)
    def test_class_ids_unchanged_so_saved_projects_load(self):
        self.assertEqual(set(re.findall(r'"CID": "([0-9A-F]{32})"', self.info)), CIDS)
    def test_no_old_publisher_name_in_the_bundle(self):
        # the account name may appear only inside the two update-check URL forms; every other occurrence fails
        for p in self.bundle.rglob("*"):
            if p.is_file(): self.assertNotIn(OLD_NAME, without_allowed(p.read_bytes()), str(p))
    def test_allow_list_is_exact(self):
        self.assertEqual(without_allowed(b"x https://github.com/aftec1570/novainsert/releases y api.github.com/repos/aftec1570/novainsert/releases/latest"), b"x https:///releases y /releases/latest")
        for bad in (b"Copyright aftec1570", b"github.com/aftec1570/other", b"com.aftec1570.NovaInsert", b"\"Vendor\": \"aftec1570\""):
            self.assertIn(OLD_NAME, without_allowed(bad))

if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"): BUNDLE = pathlib.Path(sys.argv.pop(1))
    unittest.main()
