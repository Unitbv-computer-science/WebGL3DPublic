#!/usr/bin/env python3
"""Genereaza solutia Visual Studio: WebGL3D.sln si vs/<laborator>.vcxproj.

Fiecare laborator devine un proiect de tip Makefile: Build apeleaza tools/vs_build.ps1
(CMake + Ninja + emcc), iar F5 / Ctrl+F5 deschide pagina in browser cu emrun.
Rezolvarile (labs/*/solution) devin proiecte separate, in folderul "Rezolvari", doar daca exista.
Proiectele de semestru (proiecte/pNN_*) apar in folderul "Proiecte", rezolvarile lor in
"Proiecte - rezolvari".

Rulati scriptul dupa ce adaugati un laborator:  python tools/generate_vs.py
"""

from __future__ import annotations

import uuid
from pathlib import Path
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parent.parent
VS_DIR = ROOT / "vs"
CPP_PROJECT = "8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942"
SOLUTION_FOLDER = "2150E333-8FDC-42A3-9474-1A3956D46DE8"
CONFIGS = ("Debug", "Release")
SOURCE_EXT = {".cpp", ".h", ".hpp"}
SHADER_EXT = {".vert", ".frag", ".glsl", ".wgsl"}


def guid(name: str) -> str:
    return str(uuid.uuid5(uuid.NAMESPACE_URL, f"webgl3d/{name}")).upper()


def lab_folders() -> list[Path]:
    return sorted(p for p in (ROOT / "labs").iterdir() if (p / "starter").is_dir())


def project_folders() -> list[Path]:
    root = ROOT / "proiecte"
    if not (root / "CMakeLists.txt").exists():
        return []
    return sorted(p for p in root.iterdir() if p.name != "common" and (p / "starter").is_dir())


def project_xml(name: str, target: str, lab: Path, variant: str) -> tuple[str, str]:
    folder = lab / variant
    files = sorted(p for p in folder.rglob("*") if p.is_file())
    sources = [p for p in files if p.suffix in SOURCE_EXT]
    shaders = [p for p in files if p.suffix in SHADER_EXT]
    docs = [lab / "README.md"] if (lab / "README.md").exists() else []

    def rel(p: Path) -> str:
        return "..\\" + str(p.relative_to(ROOT)).replace("/", "\\")

    configs = "\n".join(
        f'    <ProjectConfiguration Include="{c}|x64">\n'
        f"      <Configuration>{c}</Configuration>\n"
        f"      <Platform>x64</Platform>\n"
        f"    </ProjectConfiguration>"
        for c in CONFIGS
    )
    items = "\n".join(
        [f'    <ClCompile Include="{escape(rel(p))}" />' for p in sources]
        + [f'    <None Include="{escape(rel(p))}" />' for p in shaders + docs]
    )
    project = f"""<?xml version="1.0" encoding="utf-8"?>
<!-- Generat de tools/generate_vs.py. Nu editati de mana. -->
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations">
{configs}
  </ItemGroup>
  <PropertyGroup Label="Globals">
    <VCProjectVersion>17.0</VCProjectVersion>
    <ProjectGuid>{{{guid(name)}}}</ProjectGuid>
    <Keyword>MakeFileProj</Keyword>
    <ProjectName>{name}</ProjectName>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration">
    <ConfigurationType>Makefile</ConfigurationType>
    <PlatformToolset>$(DefaultPlatformToolset)</PlatformToolset>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />
  <PropertyGroup>
    <LabTarget>{target}</LabTarget>
  </PropertyGroup>
  <Import Project="WebGL3D.props" />
  <ItemGroup>
{items}
  </ItemGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />
</Project>
"""
    filters = ["Sursa", "Shadere", "Documentatie"]
    filter_defs = "\n".join(
        f'    <Filter Include="{f}">\n      <UniqueIdentifier>{{{guid(name + "/" + f)}}}</UniqueIdentifier>\n    </Filter>'
        for f in filters
    )
    filter_items = "\n".join(
        [f'    <ClCompile Include="{escape(rel(p))}">\n      <Filter>Sursa</Filter>\n    </ClCompile>' for p in sources]
        + [f'    <None Include="{escape(rel(p))}">\n      <Filter>Shadere</Filter>\n    </None>' for p in shaders]
        + [f'    <None Include="{escape(rel(p))}">\n      <Filter>Documentatie</Filter>\n    </None>' for p in docs]
    )
    filters_xml = f"""<?xml version="1.0" encoding="utf-8"?>
<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup>
{filter_defs}
  </ItemGroup>
  <ItemGroup>
{filter_items}
  </ItemGroup>
</Project>
"""
    return project, filters_xml


def main() -> None:
    VS_DIR.mkdir(exist_ok=True)
    projects: list[tuple[str, str]] = []  # (nume, folder in solutie)
    for lab in lab_folders():
        variants = [("starter", lab.name, "Laboratoare")]
        if (lab / "solution").is_dir():
            variants.append(("solution", f"{lab.name}_solution", "Rezolvari"))
        for variant, name, folder in variants:
            project, filters = project_xml(name, name, lab, variant)
            (VS_DIR / f"{name}.vcxproj").write_text(project, encoding="utf-8", newline="\r\n")
            (VS_DIR / f"{name}.vcxproj.filters").write_text(filters, encoding="utf-8", newline="\r\n")
            projects.append((name, folder))
    for proj in project_folders():
        variants = [("starter", proj.name, "Proiecte")]
        if (proj / "solution").is_dir():
            variants.append(("solution", f"{proj.name}_solution", "Proiecte - rezolvari"))
        for variant, name, folder in variants:
            project, filters = project_xml(name, name, proj, variant)
            (VS_DIR / f"{name}.vcxproj").write_text(project, encoding="utf-8", newline="\r\n")
            (VS_DIR / f"{name}.vcxproj.filters").write_text(filters, encoding="utf-8", newline="\r\n")
            projects.append((name, folder))

    # Proiectele vechi (laboratoare sterse sau rezolvari lipsa in repo-ul public) dispar.
    names = {n for n, _ in projects}
    for path in VS_DIR.glob("*.vcxproj*"):
        if path.name.split(".vcxproj")[0] not in names:
            path.unlink()

    folders = sorted({f for _, f in projects}, key=["Laboratoare", "Rezolvari", "Proiecte", "Proiecte - rezolvari"].index)
    lines = [
        "",
        "Microsoft Visual Studio Solution File, Format Version 12.00",
        "# Visual Studio Version 17",
        "VisualStudioVersion = 17.0.31903.59",
        "MinimumVisualStudioVersion = 10.0.40219.1",
    ]
    for name, _ in projects:
        lines.append(f'Project("{{{CPP_PROJECT}}}") = "{name}", "vs\\{name}.vcxproj", "{{{guid(name)}}}"')
        lines.append("EndProject")
    for folder in folders:
        lines.append(f'Project("{{{SOLUTION_FOLDER}}}") = "{folder}", "{folder}", "{{{guid("folder/" + folder)}}}"')
        lines.append("EndProject")
    lines.append("Global")
    lines.append("\tGlobalSection(SolutionConfigurationPlatforms) = preSolution")
    for c in CONFIGS:
        lines.append(f"\t\t{c}|x64 = {c}|x64")
    lines.append("\tEndGlobalSection")
    lines.append("\tGlobalSection(ProjectConfigurationPlatforms) = postSolution")
    for name, _ in projects:
        for c in CONFIGS:
            lines.append(f"\t\t{{{guid(name)}}}.{c}|x64.ActiveCfg = {c}|x64")
            lines.append(f"\t\t{{{guid(name)}}}.{c}|x64.Build.0 = {c}|x64")
    lines.append("\tEndGlobalSection")
    lines.append("\tGlobalSection(SolutionProperties) = preSolution")
    lines.append("\t\tHideSolutionNode = FALSE")
    lines.append("\tEndGlobalSection")
    lines.append("\tGlobalSection(NestedProjects) = preSolution")
    for name, folder in projects:
        lines.append(f"\t\t{{{guid(name)}}} = {{{guid('folder/' + folder)}}}")
    lines.append("\tEndGlobalSection")
    lines.append("\tGlobalSection(ExtensibilityGlobals) = postSolution")
    lines.append(f"\t\tSolutionGuid = {{{guid('solution')}}}")
    lines.append("\tEndGlobalSection")
    lines.append("EndGlobal")
    (ROOT / "WebGL3D.sln").write_text("﻿" + "\r\n".join(lines) + "\r\n", encoding="utf-8")
    print(f"WebGL3D.sln: {len(projects)} proiecte in vs/")


if __name__ == "__main__":
    main()
