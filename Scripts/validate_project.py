#!/usr/bin/env python3
"""Validate the Unreal project structure and configuration.

Run locally or from CI:
    python3 Scripts/validate_project.py

Exits 0 when the project is structurally valid, 1 otherwise.
This is a static check of project files - it is NOT a substitute for a real
Unreal build and never claims that an APK was produced.
"""

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
errors = []
checks = 0


def check(ok: bool, message: str) -> None:
    global checks
    checks += 1
    if ok:
        print(f"  PASS  {message}")
    else:
        print(f"  FAIL  {message}")
        errors.append(message)


print("== Unreal project validation ==")
print(f"root: {ROOT}\n")

# ---- Required files -------------------------------------------------------
print("-- required files --")
required = [
    "CarDemo.uproject",
    "Config/DefaultEngine.ini",
    "Config/DefaultGame.ini",
    "Config/DefaultInput.ini",
    "Config/DefaultDeviceProfiles.ini",
    "Source/CarDemo.Target.cs",
    "Source/CarDemoEditor.Target.cs",
    "Source/CarDemo/CarDemo.Build.cs",
    "Source/CarDemo/CarDemo.cpp",
    "Source/CarDemo/CarPawn.h",
    "Source/CarDemo/CarPawn.cpp",
    "Source/CarDemo/CarPlayerController.h",
    "Source/CarDemo/CarPlayerController.cpp",
    "Source/CarDemo/CarGameMode.h",
    "Source/CarDemo/CarGameMode.cpp",
    "Source/CarDemo/CityGenerator.h",
    "Source/CarDemo/CityGenerator.cpp",
    "Source/CarDemo/CarHUDWidget.h",
    "Source/CarDemo/CarHUDWidget.cpp",
    "Source/CarDemo/MainMenuWidget.h",
    "Source/CarDemo/MainMenuWidget.cpp",
    "Source/CarDemo/PauseMenuWidget.h",
    "Source/CarDemo/PauseMenuWidget.cpp",
    "Source/CarDemo/ProcMeshBuilder.h",
    "Source/CarDemo/ProcMeshBuilder.cpp",
    "Source/CarDemo/WidgetUtils.h",
    ".github/workflows/unreal-android-build.yml",
    "README.md",
    "docs/BUILD.md",
]
for rel in required:
    check((ROOT / rel).is_file(), f"exists: {rel}")

# ---- .uproject ------------------------------------------------------------
print("\n-- CarDemo.uproject --")
uproject_path = ROOT / "CarDemo.uproject"
uproject = None
if uproject_path.is_file():
    try:
        uproject = json.loads(uproject_path.read_text(encoding="utf-8"))
        check(True, "CarDemo.uproject is valid JSON")
    except json.JSONDecodeError as exc:
        check(False, f"CarDemo.uproject is valid JSON ({exc})")

if uproject:
    check(uproject.get("FileVersion") == 3, "FileVersion == 3")
    check(bool(uproject.get("EngineAssociation")), f"EngineAssociation set ({uproject.get('EngineAssociation')})")
    modules = uproject.get("Modules") or []
    names = [m.get("Name") for m in modules]
    check("CarDemo" in names, "module 'CarDemo' declared")
    plugins = {p.get("Name"): p for p in (uproject.get("Plugins") or [])}
    check(plugins.get("ProceduralMeshComponent", {}).get("Enabled") is True,
          "ProceduralMeshComponent plugin enabled")

# ---- Config ---------------------------------------------------------------
print("\n-- Config --")
engine_ini = (ROOT / "Config/DefaultEngine.ini").read_text(encoding="utf-8") if (ROOT / "Config/DefaultEngine.ini").is_file() else ""
for needle, desc in [
    ("GameDefaultMap=/Engine/Maps/Entry", "GameDefaultMap uses engine Entry map (no binary content required)"),
    ("GlobalDefaultGameMode=/Script/CarDemo.CarGameMode", "default game mode is CarDemo.CarGameMode"),
    ("Orientation=Landscape", "Android orientation is Landscape"),
    ("PackageName=com.rushi.cardemo", "Android package name set"),
    ("bBuildForArm64=True", "ARM64 build enabled"),
    ("bPackageDataInsideApk=True", "content packaged inside APK"),
    ("TargetedHardwareClass=Mobile", "hardware target is Mobile"),
    ("r.MobileHDR=False", "mobile HDR disabled for performance"),
]:
    check(needle in engine_ini, desc)

game_ini = (ROOT / "Config/DefaultGame.ini").read_text(encoding="utf-8") if (ROOT / "Config/DefaultGame.ini").is_file() else ""
check("UIScaleRule=ShortestSide" in game_ini, "UI scale rule set for phone screens")

input_ini = (ROOT / "Config/DefaultInput.ini").read_text(encoding="utf-8") if (ROOT / "Config/DefaultInput.ini").is_file() else ""
check("DefaultTouchInterface=None" in input_ini, "virtual touch interface disabled (custom buttons used)")

# ---- C++ sanity -----------------------------------------------------------
print("\n-- C++ source sanity --")
for header in sorted((ROOT / "Source").rglob("*.h")):
    rel = header.relative_to(ROOT)
    text = header.read_text(encoding="utf-8")
    gen_name = header.name.replace(".h", ".generated.h")
    if "GENERATED_BODY()" in text:
        check(gen_name in text, f"{rel}: includes {gen_name}")
        gen_pos = text.find(f'#include "{gen_name}"')
        after = text[gen_pos + len(f'#include "{gen_name}"'):] if gen_pos >= 0 else ""
        check("#include" not in after.split("class")[0] if after else True,
              f"{rel}: no #include after generated header")
    else:
        check(True, f"{rel}: plain header (no UHT types)")

for source in sorted((ROOT / "Source").rglob("*.cpp")):
    rel = source.relative_to(ROOT)
    text = source.read_text(encoding="utf-8")
    check(".generated.h" not in text, f"{rel}: no generated include in cpp")

# ---- Workflow -------------------------------------------------------------
print("\n-- GitHub workflow --")
wf = ROOT / ".github/workflows/unreal-android-build.yml"
if wf.is_file():
    text = wf.read_text(encoding="utf-8")
    check("workflow_dispatch" in text, "workflow_dispatch trigger present")
    check("BuildCookRun" in text, "real UAT BuildCookRun command referenced")
    check("upload-artifact" in text, "artifact upload configured")
    check("if: failure()" in text or "if: ${{ failure() }}" in text, "log upload on failure configured")
    try:
        import yaml  # type: ignore
        yaml.safe_load(text)
        check(True, "workflow YAML parses")
    except ImportError:
        check(True, "workflow YAML check skipped (PyYAML unavailable)")
    except Exception as exc:  # noqa: BLE001
        check(False, f"workflow YAML parses ({exc})")

# ---- Summary --------------------------------------------------------------
print(f"\n{checks} checks run, {len(errors)} failed")
if errors:
    print("\nRESULT: FAIL")
    sys.exit(1)
print("\nRESULT: PASS")
sys.exit(0)
