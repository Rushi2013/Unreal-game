# UE5 Car Demo — Android (Unreal Engine 5.7)

A small but complete **3D car-driving demo for Android**, written as a fully
**source-driven Unreal Engine 5.7 project**: the car, the city, the UI and all
gameplay are generated in C++ at runtime. A clean checkout has **zero binary
content dependencies** (no `.uasset`/`.umap` required), which is exactly what
an automated CI build needs — the project can be cooked and packaged directly
from this repository.

> **Build status: FAILED — no compatible engine with Android support on the
> available runners.** The pipeline has been executed for real: project
> validation passed (74 checks), the 30 GB Epic engine image was pulled and
> UAT `BuildCookRun` genuinely started, then UnrealBuildTool refused with
> *"The Android platform is not supported from this engine distribution"* —
> the official `ghcr.io/epicgames/unreal-engine` images are Linux installed
> builds without Android target-platform support. A genuine APK needs an
> engine installed/built **with Android support** (Epic Launcher install or
> source build) on a capable runner — see [docs/BUILD.md](docs/BUILD.md).
> No fake or placeholder APK is ever produced or published.

## Features

| # | Requirement | Implementation |
|---|-------------|----------------|
| 1 | UE5 Android-compatible project | `CarDemo.uproject` (UE 5.7), Android config in `Config/DefaultEngine.ini` |
| 2 | 3D driving environment | Procedural city: road grid with dashed/edge markings, sidewalks, buildings, trees, streetlights, sky atmosphere + fog (`CityGenerator.cpp`) |
| 3 | 3D car + third-person camera | Procedural car mesh + spring-arm chase camera (`CarPawn.cpp`) |
| 4 | Smooth movement | Arcade dynamics: acceleration, braking, reverse, speed-sensitive steering, swept collision sliding |
| 5 | Touch controls | `<` `>` steering buttons, GAS, BRAKE/REVERSE — press-and-hold, multi-touch capable (`CarHUDWidget.cpp`) |
| 6 | Speedometer in km/h | Live on-screen readout, updated 10×/s |
| 7 | Reset-car button | RESET teleports the car to the start pose |
| 8 | Start screen | PLAY / EXIT (`MainMenuWidget.cpp`) |
| 9 | Pause & resume | PAUSE button / Esc → RESUME / RESTART / QUIT overlay |
| 10 | Collision detection | Chassis sweep + box colliders on buildings, trees, lamps, ground |
| 11 | Landscape mode | `Orientation=Landscape` in Android runtime settings |
| 12 | Mobile optimization | Unlit vertex-color rendering, HDR off, no Lumen/virtual shadows, CSM capped, tiny memory footprint |
| 13 | Lightweight/procedural assets | Engine basic-shape-style procedural meshes + engine-shipped vertex-color materials |
| 14 | UI scaling across screens | UMG with `ShortestSide` DPI rule + corner-anchored layout |

## Controls

| Touch | Action | Keyboard (editor/desktop testing) |
|-------|--------|-----------------------------------|
| `<` button | Steer left | A / Left |
| `>` button | Steer right | D / Right |
| GAS button | Accelerate | W / Up |
| BRAKE button | Brake (hold at standstill to reverse) | S / Down |
| RESET button | Reset car to start | R |
| PAUSE button | Pause / resume menu | Esc / P |

## Project layout

```
CarDemo.uproject            UE 5.7 project (module: CarDemo)
Config/                     Engine/Game/Input/DeviceProfiles configuration
Source/CarDemo/
  CarGameMode.*             Game flow: menu → drive → pause → quit
  CarPawn.*                 Car physics (arcade), camera, wheel animation
  CarPlayerController.*     Touch + keyboard input routing
  CityGenerator.*           Procedural city, sky, lights, colliders
  ProcMeshBuilder.*         Procedural geometry + vertex-color material resolution
  CarHUDWidget.*            Speedometer + touch buttons
  MainMenuWidget.*          Start screen (Play/Exit)
  PauseMenuWidget.*         Pause overlay (Resume/Restart/Quit)
  WidgetUtils.h             C++ UMG helpers
Scripts/
  validate_project.py       Static project validation (runs in CI and locally)
  report_environment.sh     Runner capability report
  ci_preflight.sh           Hard go/no-go checks before a real build
  ci_build_android.sh       Real UAT BuildCookRun + APK verification
.github/workflows/
  unreal-android-build.yml  The automated APK build pipeline
Assets/CarConcept/          Optional car model (FBX/GLB) for later import — NOT used by the build
Tools/                      Optional editor scripts (require a desktop editor)
docs/BUILD.md               How to get a real APK built (runner requirements)
```

## How the game works without binary assets

Everything visible is generated from C++ at startup:

- **Geometry**: `FProcMeshBuilder` emits boxes/cylinders/quads with per-vertex
  colors into `UProceduralMeshComponent` sections (a handful of draw calls).
- **Materials**: engine-shipped vertex-color materials are resolved at runtime
  (`DefaultTextMaterialOpaque` → `VertexColorViewMode_ColorOnly` →
  `WidgetVertexColorMaterial` → default grey material as last resort). No
  project materials are required for cooking.
- **Map**: the engine's built-in `/Engine/Maps/Entry` is used as the default
  map; the city and car are spawned at BeginPlay.
- **UI**: UMG widget trees are constructed programmatically (no widget
  blueprints).

## Engine & toolchain

- **Engine**: Unreal Engine **5.7** (`EngineAssociation: "5.7"`; the code is
  compatible with 5.5–5.8 — change the association and workflow `engine_tag`
  input to retarget).
- **Android**: package `com.rushi.cardemo`, ARM64, OpenGL ES 3.1
  (`bBuildForES31=True`), landscape, content inside APK, min SDK 26, target 33.
- **CI engine images**: `ghcr.io/epicgames/unreal-engine:dev-5.7`
  (this repo's owner has Epic GitHub access — image pulls are authenticated
  via the `UE_GITHUB_TOKEN` repository secret).

## Building the APK

```
Actions → "Unreal Android APK" → Run workflow
```

The pipeline: **validate project → preflight environment → pull engine →
verify Android SDK/NDK → real UAT `BuildCookRun` → verify the APK is a genuine
Android package (zip magic, `AndroidManifest.xml`, native libs) → upload
artifact**. Logs are uploaded on failure, and the job is never green without a
verified APK. Full runner requirements and options: **[docs/BUILD.md](docs/BUILD.md)**.

## Roadmap / known limitations

- No audio (no sound assets; procedural audio is out of scope for this demo).
- The optional `Assets/CarConcept` model is not imported by CI; the game uses
  the procedural car. Import it later in the editor if desired (see `Tools/`).
- `dev-slim` engine images may lack Android target-platform modules — the
  workflow prefers the full `dev-*` images and verifies at build time.
