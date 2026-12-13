"""Read-only integrity and optional target-project check. Python 3.9+, no dependencies."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import sys
from urllib.parse import unquote
from zipfile import ZipFile

DATA = Path(__file__).resolve().parent
ROOT = DATA.parent


def digest(path):
    state = hashlib.sha256()
    with path.open("rb") as src:
        for block in iter(lambda: src.read(1024*512), b""):
            state.update(block)
    return state.hexdigest()


def inside(base, relative):
    path = (base / relative).resolve()
    if base != path and base not in path.parents:
        raise ValueError("越出检查目录 " + str(relative))
    return path


def table(filename):
    with (DATA/filename).open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def obj(filename):
    return json.loads((DATA/filename).read_text(encoding="utf-8-sig"))


def check():
    problems = []

    def expect(ok, description):
        if not ok:
            problems.append(str(description))

    manifest = obj("integrity.json")
    for f, expected in manifest["files"].items():
        file = inside(ROOT, f)
        expect(file.is_file() and digest(file) == expected, "缺失或内容改动 " + f)
    catalog = obj("catalog.json")
    notes = {Path(item["note"]).stem: inside(ROOT, item["note"]) for item in catalog}
    expect(len(notes) == len(catalog), "笔记重名")
    canvas = ROOT / "从制作到通关.canvas"
    graph = json.loads(canvas.read_text(encoding="utf-8-sig"))
    ids = set(node["id"] for node in graph["nodes"])
    for edge in graph["edges"]:
        expect(edge["fromNode"] in ids and edge["toNode"] in ids, "白板连接失效")
    lookup = set(notes) | {canvas.name} | {p.name for p in (ROOT/"附件").iterdir() if p.is_file()}
    texts = [(p, p.read_text(encoding="utf-8-sig")) for p in notes.values() if p.is_file()]
    for node in graph["nodes"]:
        if "file" in node:
            expect(inside(ROOT, node["file"]).is_file(), "白板缺失文件 " + node["file"])
        if "text" in node:
            texts.append((canvas, node["text"]))
    count = 0
    for path, text in texts:
        for name in re.findall(r"\[\[([^\]\|#]+)", text):
            count += 1
            expect(name in lookup, path.name + " → " + name)
        for target in re.findall(r"\]\(([^)]+)\)", text):
            if target.startswith(("http://", "https://", "#")):
                continue
            count += 1
            link = unquote(target.split("#", 1)[0])
            dst = inside(ROOT, path.parent / link)
            expect(dst.is_file(), path.name + " → " + target)
    base = table("baseline.csv")
    rows = table("packages.csv")
    with ZipFile(DATA/"HomeEscape-UE58.zip") as z:
        members = set(z.namelist())
        expect(z.testzip() is None, "参考 ZIP 损坏")
        expect(members == {r["project_relative_path"] for r in rows if r["in_reference_zip"] == "1"}, "参考包成员不一致")
        for row in base:
            key = row["project_relative_path"]
            if key in members:
                actual = hashlib.sha256(z.read(key)).hexdigest()
            else:
                actual = digest(inside(DATA, key))
            expect(actual == row["sha256"], "基准文件变更 " + key)
    expect({x["project_relative_path"] for x in rows if x["in_reference_zip"] == "0"} ==
           {x["project_relative_path"] for x in table("replacements.csv")}, "资源替换清单未对应")
    with ZipFile(DATA/"ResidenceStudy-UE58.zip") as z:
        expect(z.testzip() is None, "布局示例 ZIP 损坏")
        expect({"ResidenceStudy.uproject", "Content/ResidenceStudy/L_ResidenceStudy.umap",
                "Config/DefaultEngine.ini"}.issubset(z.namelist()), "缺少示例入口")
        expect(not any(x.startswith(("Plugins/","Content/HearthHouse/")) for x in z.namelist()), "示例含意外依赖")
    scene = obj("scene.json")
    ids = set(a["name"] for a in scene)
    expect(len(ids) == len(scene) == len(table("actors.csv")) == 660, "场景记录不一致")
    expect(all(not a["parent"] or a["parent"] in ids for a in scene), "场景父子引用错误")
    expect(all((DATA/"HLSL"/file).is_file() for parts in obj("shaders.json").values() for _, file in parts),
           "着色片段缺失")
    print("笔记 %d，内部链接 %d，场景记录 %d，基准文件 %d，完整性清单 %d" %
          (len(notes), count, len(scene), len(base), len(manifest["files"])))
    for item in problems:
        print("需要核对", item)
    if problems:
        return 1
    print("PASS 资料与随附文件一致。没有访问 UE 工程或联网。此结果不代表完整游戏已经编译或通关。")
    return 0


def compare(root):
    root = root.expanduser().resolve(strict=True)
    if root.is_file() and root.suffix.lower() == ".uproject":
        root = root.parent
    if not root.is_dir() or not (root/"Content").is_dir() or not any(root.glob("*.uproject")):
        raise ValueError("请选择自己的 .uproject 或包含项目文件和 Content 的目录")
    stats = {"一致": 0, "内容不同": 0, "未找到": 0}
    for row in table("packages.csv"):
        rel = row["project_relative_path"]
        path = inside(root, rel)
        status = "未找到" if not path.is_file() else ("一致" if digest(path) == row["sha256"] else "内容不同")
        stats[status] += 1
        if status != "一致":
            print(status, rel)
    print("可选对照结果", stats)
    print("按目标工程相对路径比较。重做、另存、替代和改名均可能不同，差异不等于笔记缺失或工程故障。")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="离线检查随库资料，不写入也不解压。")
    parser.add_argument("--project", type=Path, help="可选，仅比较你指定的 UE 工程")
    args = parser.parse_args()
    try:
        result = check()
        if args.project and result == 0:
            compare(args.project)
    except Exception as ex:
        print("检查未完成", ex)
        result = 1
    sys.exit(result)

