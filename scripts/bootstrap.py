#!/usr/bin/env python3
"""Generate the initial, intentionally unimplemented DSA Lab problem skeletons."""
import json
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]


def write_starter(path, content):
    """Create a scaffold only once so rerunning the generator preserves edits."""
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")


def chapter_path(group):
    return f"{group['id']}-{group['slug']}"


def header_path(group, problem_id, name):
    return f"{chapter_path(group)}/lib/dsa/{problem_id}-{name}.hpp"


def statement(group, problem):
    kind = problem["kind"]
    if kind == "BUILD":
        contract = f"Implement the component(s) `{', '.join(problem['provides'])}` as reusable C++20 code under `{chapter_path(group)}/lib/dsa/`."
    elif kind == "SOLVE":
        contract = "Implement this problem as a standalone C++20 program in the pset source file. Read the workload from standard input and write the requested result to standard output."
    else:
        contract = f"Build the `{', '.join(problem['provides'])}` command-line program in its dedicated tool directory."
    lines = [
        f"# {problem['id']} — {problem['title']}", "", f"**Problem set:** {group['id']} {group['title']}  ",
        f"**Kind:** {kind} · **Difficulty:** {problem['difficulty']}/5", "", "## Problem", "",
        problem["synopsis"], "", "## Requirements", "", contract, "",
    ]
    lines += ["", "## Interfaces and files", ""]
    if kind == "BUILD":
        lines += [f"- Public header(s): `{', '.join(header_path(group, problem['id'], x) for x in problem['provides'])}`."]
        lines += [f"- Dependencies listed by the curriculum: {', '.join('`' + x + '`' for x in problem['uses']) or 'none'}."]
        lines += [f"- Add descriptive C++ tests in `{chapter_path(group)}/tests/{problem['id']}.cpp` using `TEST_CASE` and `REQUIRE` from `harness/test.hpp`."]
    elif kind == "SOLVE":
        lines += [f"- Starter program: `{chapter_path(group)}/psets/{problem['id']}.cpp`.",
                  f"- Add stdin/stdout golden cases in `{chapter_path(group)}/tests/{problem['id']}.json`; each case has `name`, `input`, and `expected` fields.",
                  "- The curriculum synopsis identifies the required algorithmic behavior. Define and document a concrete input/output grammar before adding golden cases."]
    else:
        lines += [f"- Tool directory: `{chapter_path(group)}/tools/{problem['id']}-{problem['slug']}/`.",
                  f"- `main.cpp` is the program entry point; `{chapter_path(group)}/tests/{problem['id']}.json` contains named stdin/stdout golden cases.",
                  "- Document supported options, exact input format, output format, and error behavior in this problem statement."]
    lines += ["", "## Constraints and edge cases", "",
              "Use this section for problem-specific bounds, tie rules, invalid-input behavior, and other edge cases that are not already covered by the problem statement.", ""]
    return "\n".join(lines)


def main():
    curriculum = yaml.safe_load((ROOT / "CURRICULUM.yaml").read_text(encoding="utf-8"))
    catalog = {"schema": curriculum["schema"], "course": curriculum["course"], "psets": []}
    total = 0
    for group in curriculum["psets"]:
        catalog["psets"].append({k: group[k] for k in ("id", "slug", "title", "theme", "depends_on", "problems")})
        pset_dir = chapter_path(group)
        chapter = ROOT / pset_dir
        tests_dir = chapter / "tests"
        for directory in ("psets", "tests", "tools", "lib/dsa"):
            (chapter / directory).mkdir(parents=True, exist_ok=True)
        pset_readme = [f"# {group['id']} — {group['title']}", "", f"**Theme:** {group['theme']}", "", "## Problem index", ""]
        for item in group["problems"]:
            pset_readme.append(f"- [{item['id']} {item['title']}](#problem-{item['id']}) ({item['kind']}): {item['synopsis']}")
        pset_readme += ["", "## Problem statements", ""]
        for problem in group["problems"]:
            total += 1
            problem["slug"] = problem["title"].lower().replace(" (stretch)", "").replace(" ", "-")
            block = statement(group, problem).splitlines()
            block[0] = f"## Problem {problem['id']}: {problem['title']}"
            for index, line in enumerate(block[1:], 1):
                if line.startswith("## "):
                    block[index] = "### " + line[3:]
            pset_readme.extend([f"<a id=\"problem-{problem['id']}\"></a>", *block, ""])
            if problem["kind"] == "BUILD":
                test_path = tests_dir / f"{problem['id']}.cpp"
                includes = "#include \"test.hpp\"\n"
                for header in problem["provides"]:
                    includes += f"#include <dsa/{problem['id']}-{header}.hpp>\n"
                write_starter(test_path, includes + f"\n// Add named behavioral checks for {problem['title']} here.\n// Example: TEST_CASE(\"describes one behavior\") {{ REQUIRE(expression); }}\n")
                for header in problem["provides"]:
                    hp = chapter / "lib" / "dsa" / f"{problem['id']}-{header}.hpp"
                    hp.parent.mkdir(parents=True, exist_ok=True)
                    if not hp.exists():
                        write_starter(hp, f"#pragma once\n\nnamespace dsa {{\n// TODO: implement {header}.\n}}  // namespace dsa\n")
            elif problem["kind"] == "SOLVE":
                source_path = chapter / "psets" / f"{problem['id']}.cpp"
                write_starter(source_path, f"// {problem['title']} — see README.md#problem-{problem['id']} for the statement.\n#include <iostream>\n\nint main() {{\n    // TODO: implement the specified solution.\n    return 0;\n}}\n")
                write_starter(tests_dir / f"{problem['id']}.json", '{\n  "cases": [],\n  "_comment": "Add cases with name, input, and expected fields; expected output is compared byte-for-byte."\n}\n')
            else:
                tool = chapter / "tools" / f"{problem['id']}-{problem['slug']}"
                tool.mkdir(parents=True, exist_ok=True)
                write_starter(tool / "main.cpp", f"// {problem['title']} — see README.md#problem-{problem['id']}.\n#include <iostream>\n\nint main() {{\n    // TODO: implement this command-line tool.\n    return 0;\n}}\n")
                case_path = tests_dir / f"{problem['id']}.json"
                write_starter(case_path, '{\n  "cases": [],\n  "_comment": "Add cases with name, input, and expected fields; expected output is compared byte-for-byte."\n}\n')
        for directory in ("psets", "tests", "tools", "lib/dsa"):
            path = chapter / directory
            if not any(path.iterdir()):
                write_starter(path / ".gitkeep", "")
        write_starter(chapter / "README.md", "\n".join(pset_readme))
    (ROOT / "catalog.json").write_text(json.dumps(catalog, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    if total != curriculum["course"]["problem_count"]:
        raise SystemExit(f"catalog says {curriculum['course']['problem_count']} problems but found {total}")
    print(f"Generated starter structure for {total} problems")


if __name__ == "__main__":
    main()
