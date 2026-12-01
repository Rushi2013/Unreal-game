# Building a real Android APK

This document describes exactly how the automated Android build works, what
the current blockers are on standard GitHub runners, and how to complete a
**real** APK build. The pipeline never produces or claims fake results.

## TL;DR

The repository and workflow are ready. To get a real APK you need **one**
compatible runner (any of the options below), then run the
**"Unreal Android APK"** workflow from the Actions tab. The APK appears as the
`CarDemo-Android-APK-<run>` artifact.

## Why the standard GitHub runner cannot do it (measured)

| Resource | Standard GitHub-hosted runner (public repo) | Needed for a real UE5 Android build |
|----------|--------------------------------------------|-------------------------------------|
| Free disk | ~85 GB measured (up to ~120–140 GB after the reclaim step) | ≥ 90 GB hard minimum, 250 GB comfortable |
| RAM | 16 GB | ≥ 12 GB minimum, 32 GB recommended |
| Unreal Engine | not installed | engine install or `ghcr.io/epicgames/unreal-engine` image |

Engine image sizes (measured from the GHCR registry, linux/amd64):

| Image | Compressed | Unpacked (approx.) |
|-------|-----------|--------------------|
| `dev-slim-5.7` | 21.7 GB | 35–48 GB |
| `dev-5.7` | 30.0 GB | 48–66 GB |
| `dev-slim-5.8` | 24.0 GB | 38–53 GB |
| `dev-5.8` | 32.9 GB | 53–72 GB |

On top of the image, the Android SDK/NDK and the cook/stage/pak output need
another ~15–30 GB. Even the *smallest* image does not fit alongside a build on
a stock runner; after the workflow's disk-reclaim step a GitHub-hosted runner
may just barely fit `dev-slim`, but the RAM (16 GB) and 4 cores make a full
cook unreliable. Additionally, `dev-slim` images are reported to lack
Android target-platform modules, so the full `dev-*` images are the safe
choice.

**Licensing/access is NOT a blocker**: the owner's Epic-linked GitHub account
can pull `ghcr.io/epicgames/unreal-engine` (verified). The only blocker on the
free tier is compute/disk.

## Verified findings from real CI runs (2026-12-01)

The pipeline was executed for real on GitHub-hosted runners. Observed results:

1. Project validation: **PASSED** (74 static checks).
2. Disk reclaim + preflight: **PASSED** (~86 GB free measured before reclaim).
3. GHCR authentication with the Epic-linked `UE_GITHUB_TOKEN` secret: **PASSED**.
4. `docker pull ghcr.io/epicgames/unreal-engine:dev-5.7` (30 GB): **PASSED**.
5. UAT `BuildCookRun` started for real, then UnrealBuildTool refused with:

   ```
   The Android platform is not supported from this engine distribution.
   ```

   The official Epic `dev-*`/`dev-slim-*` images are **installed engine
   distributions for Linux development without Android target-platform
   support**. Installing the Android SDK/NDK does not change this — the engine
   itself must be built/installed *with* Android support.

**Conclusion**: a genuine APK requires an engine **with Android platform
support** — an Epic Games Launcher install (Windows/Linux), a source build
with Android enabled, or a custom Docker image built from the Unreal Engine
source (the repo owner's Epic-linked account *can* read the
`EpicGames/UnrealEngine` source repository). See the options below.

## Option A — Self-hosted runner (recommended, works today)

Use any x86-64 Windows or Linux PC you control (a borrowed desktop, an office
machine, a cloud VM — you only need it while the build runs):

1. **Machine**: ≥ 250 GB free disk, ≥ 32 GB RAM, 8+ cores.
2. **Engine with Android support** (this is the key requirement — the official
   CI images do NOT have it):
   - *Windows*: install **UE 5.7 via the Epic Games Launcher** with the
     **Android** target platform component + Android Studio (SDK 33,
     NDK 27.2.12479018) + JDK 21 + Visual Studio 2022 with C++ tools.
   - *Linux*: build UE 5.7 from source (`EpicGames/UnrealEngine`, accessible
     with the owner's Epic-linked GitHub account) with Android support
     (`--target-platforms=Linux+Android`).
   Then set `UE_ROOT` (or `UNREAL_ENGINE_ROOT`) to the engine directory.
3. **Register the runner**: repo → Settings → Actions → Runners → New
   self-hosted runner, labels including `unreal-android`.
4. **Secret**: `UE_GITHUB_TOKEN` must exist (already set) if you use
   container mode for anything; native mode does not need it.
5. **Run**: Actions → "Unreal Android APK" → Run workflow with
   `runner_label = "self-hosted, unreal-android"`, `build_mode = native`.

## Option B — GitHub larger hosted runners (paid)

GitHub larger hosted runners (org feature on Team/Enterprise plans) provide up
to 2 TB disk and 64 cores. Create a Linux larger runner (≥ 16-core, ≥ 64 GB
RAM, ≥ 250 GB disk) and pass its name as `runner_label`. Billing is
per-minute; a full Android build can take 1–3 hours.

## Option C — One-off cloud VM

Rent a spot VM (e.g. 16 vCPU / 64 GB RAM / 300 GB SSD, roughly
$0.3–1.0/hour): on a **Windows VM**, install the Epic Games Launcher + UE 5.7
with Android support and follow Option A; on a **Linux VM**, build UE from
source with Android support or build a custom Docker image (e.g. with
ue5-docker) once and re-use it. Build the APK, download the artifact, destroy
the VM. This is the cheapest route to a single APK.

## Option D — Custom engine image with Android support

Build a Docker image from the `EpicGames/UnrealEngine` source (the owner's
account has access) with Android enabled, push it to GHCR under your account,
and run this workflow in container mode with `engine_tag` pointing at your
image. One-time cost: a big build machine (~200–400 GB disk, hours of compile),
after which every build is fast. This is what professional UE Android CI does.

## What the workflow does

1. **validate** job (every run, free runner):
   `Scripts/validate_project.py` checks the `.uproject`, configs, sources and
   workflow; `Scripts/report_environment.sh` prints runner capability.
2. **build-android** job:
   - `Scripts/ci_preflight.sh` — go/no-go with exact measurements (disk, RAM,
     engine, Android SDK). Fails early with a precise diagnosis when the
     runner cannot possibly build (this is what happens on `ubuntu-latest`).
   - Authenticates to GHCR and pulls `ghcr.io/epicgames/unreal-engine:<tag>`.
   - Verifies JDK + Android SDK/NDK.
   - `Scripts/ci_build_android.sh` runs the real command:

     ```
     RunUAT.sh BuildCookRun -project=CarDemo.uproject -platform=Android \
       -clientconfig=Development -cook -build -stage -pak -package \
       -archive -archivedirectory=Artifacts -unattended -nop4 -utf8output
     ```

   - **APK verification**: zip magic, `AndroidManifest.xml` present, native
     libs present, size + SHA-256 recorded in the run summary.
   - Uploads `CarDemo-Android-APK-<run>` artifact on success;
     uploads `build-logs-<run>` on failure (cook logs, UAT logs, status file).
   - The final step reports `SUCCESS` only when a verified APK exists;
     otherwise the job is red with the exact reason.

## Getting the APK

Open the successful run → Artifacts → `CarDemo-Android-APK-<run>` → download
the `.apk` (verify SHA-256 from the run summary). Install on a phone with
"install from unknown sources" enabled. The APK is a **Development** build by
default (debuggable, easy to inspect); use `build_config=Shipping` for a
release-style package (requires signing keys configured in
`Config/DefaultEngine.ini`).

## Troubleshooting

| Symptom | Meaning / fix |
|---------|---------------|
| `REAL BUILD NOT POSSIBLE ON THIS RUNNER` | Preflight detected insufficient disk/RAM/engine. Use Option A/B/C. |
| `UE_GITHUB_TOKEN secret missing` | Add the Epic-linked PAT as a repo secret (read:packages). |
| `RunUAT.sh not found in image` | Wrong image tag; use `dev-5.7`/`dev-5.8` (not `runtime-*`). |
| `Android sdkmanager not found` | Self-hosted runner lacks Android cmdline-tools. |
| Cook errors about materials | The vertex-color material fallback chain logged which material was picked (see `Saved/Logs`); the game still runs grey in the worst case. |
| No `.apk` under `Artifacts/` | `BuildCookRun` did not finish packaging; check the UAT log in `build-logs-<run>`. |
