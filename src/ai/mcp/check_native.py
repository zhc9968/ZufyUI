"""Optional integration smoke test. Run from an MSVC developer shell."""
import os
from pathlib import Path
import subprocess
import tempfile

from common import decode
from design import cpp, serialize, validate, preview
from workspace import Workspace

HERE = Path(__file__).resolve().parent
SOURCE = HERE.parents[1]
PROBE = r'''
#include <iostream>
#include <fstream>
#include <sstream>
#include "ZufyUI/declarative/Json.h"
#include "DesignerSerialization.h"
std::string load(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream contents;
    contents << in.rdbuf();
    return contents.str();
}
int main(int argc, char**) {
    namespace d = ZufyUI::Designer;
    d::DesignerDocument doc;
    std::wstring error;
    if (argc == 1) {
        // Exercise the common UI subset, not the full workbench template.
        if (!doc.LoadJson(LR"ui({"schema":"zufyui.ui.v1","root":{
            "id":"main","type":"ColumnBox","props":{"spacing":8},
            "children":[{"id":"title","type":"Label","props":{"text":"计数"}}]
        }})ui", &error) || !d::SaveDocumentFile(L"design.json", doc, &error)) {
            std::wcerr << error << std::endl;
            return 1;
        }
        return 0;
    }
    if (!d::LoadDocumentFile(L"design.json", doc, &error)) {
        std::wcerr << error << std::endl;
        return 1;
    }
    if (doc.Root().At(L"props").At(L"spacing").number != 17 ||
        doc.NodeCount() != 2 ||
        doc.Root().At(L"children").items.at(0).At(L"props").At(L"text").text != L"计数") return 2;
    auto parsed = ZufyUI::decl::parseNode(load("decl.json"));
    if (!parsed.ok) return 3;
    std::cout << "C++ read designer nodes: " << doc.NodeCount() << "\n";
}
'''


def run():
    with tempfile.TemporaryDirectory(dir=HERE) as name:
        root = Path(name)
        env = dict(os.environ, TEMP=name, TMP=name)
        flags = ["cl.exe", "/nologo", "/EHsc", "/std:c++20", "/utf-8", "/bigobj",
                 "/DUNICODE", "/D_UNICODE", "/I" + str(SOURCE / "include"),
                 "/I" + str(SOURCE / "ZufyUIDesigner")]

        def execute(argv):
            subprocess.run(argv, cwd=root, env=env, check=True, timeout=120)

        (root / "probe.cpp").write_text(PROBE, encoding="utf-8")
        execute(flags + ["probe.cpp", "user32.lib", "gdi32.lib", "advapi32.lib",
                         "comdlg32.lib", "oleaut32.lib", "shlwapi.lib"])
        execute([str(root / "probe.exe")])
        w = Workspace(root, True)
        base = w.call("design_read", {})
        print("Python read designer nodes:", len(validate(base["document"])))
        preview(base["document"])
        plan = w.call("dry_run", dict(id=base["document"]["root"]["id"], props={"spacing": 17},
                                     expected=base["sha256"]))
        w.call("apply", dict(token=plan["token"], confirm=plan["after"]))
        doc = decode((HERE / "design.json").read_bytes())
        (root / "decl.json").write_bytes(serialize(doc))
        execute([str(root / "probe.exe"), "check"])
        (root / "generated.cpp").write_text(cpp(doc), encoding="utf-8")
        execute(flags + ["/Zs", "generated.cpp"])
        print("C++ interop OK")


if __name__ == "__main__":
    run()
