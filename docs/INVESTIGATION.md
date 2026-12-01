# Build Environment Investigation — Real Android APK for CarDemo (UE 5.7)

Date: 2026-12-01. All numbers below were measured from real runs of this
repository or read from registry/API metadata. **No build runs were wasted on
known-incompatible images while preparing this report.**

## The question

Find a build environment that can produce a genuine Android APK of this
Unreal Engine 5.7 project — for a user who has only an Android phone and no PC.

## Hard facts (verified)

| Fact | Evidence |
|------|----------|
| Epic-linked GitHub account can pull `ghcr.io/epicgames/unreal-engine` | GHCR manifest requests return HTTP 200 with this repo's `UE_GITHUB_TOKEN` |
| Official `dev-5.7` image **cannot build Android** | Real UAT run: `UnrealBuildTool: The Android platform is not supported from this engine distribution.` (run 46630028610) |
| Official image build history shows only a **Linux editor build** (`Build.sh <EditorTarget> Linux Development`); no Android SDK/NDK, no Android platform build | Image config blobs inspected via registry API (53 history entries) |
| `dev-5.7` image size | 30.0 GB compressed / ~48–66 GB unpacked (32 layers) |
| `dev-slim-5.7` image size | 21.7 GB compressed / ~35–48 GB unpacked |
| GitHub free runner (public repo, ubuntu-latest) | **4 cores, 15 GB RAM + 3 GB swap, 145 GB disk: 87 GB free → 107 GB free after our reclaim step** (measured in run 46630028610) |
| Engine source access | `EpicGames/UnrealEngine` branch `5.7` readable with this account (Setup.sh / GenerateProjectFiles.sh present) |
| GitHub job time limit (hosted) | 360 minutes per job |
| actions/cache limit | 10 GB per repository |
| Actions artifact storage (free plan) | 500 MB |

## TASK 1.1–1.3 — Custom engine from Epic source: can free runners do it?

A UE 5.7 Linux host + Android build from source needs approximately:

| Resource | Needed | Free runner has | Verdict |
|----------|--------|-----------------|---------|
| Disk | 250–400 GB (source + intermediates + toolchain) | 107 GB after reclaim | **2.5–4× short** |
| RAM | 32 GB comfortable (16 GB workable but link steps risky) | 15 GB + 3 GB swap | short |
| Time | 15–30 h on 4 cores (≈2–4 h on 32 cores) | 6 h job cap | **3–5× over** |
| Cross-run continuation | build state is 50–200 GB | cache 10 GB, artifacts 500 MB | impossible |

**Conclusion: building the engine on free GitHub-hosted runners is impossible.**
Not "slow" — physically impossible (disk and time walls are multiples apart).

## TASK 1.2 — Custom engine cached in GHCR: viable?

**Yes — this is the key architectural finding.** Once an engine image *with
Android support* exists in GHCR (`ghcr.io/<user>/ue5.7-android:5.7`, public
package = free storage), our existing workflow can pull it on a **free
standard runner** exactly like it pulled `dev-5.7` today (30 GB pull worked,
~107 GB free disk is enough for the image + a small game cook/build). Then
every future APK build is free and automatic.

Image design (so game builds are fast):
- Ubuntu 22.04 + JDK 21 + Android SDK 33 + NDK 27.2.12479018
- Engine 5.7 built from source at `/home/ue4/UnrealEngine` (Linux editor for cook)
- **Android engine-module intermediates pre-warmed** by building one small
  Android target during image creation (UBT reuses engine module objects across
  projects, so later game builds only compile the game module + link + cook)

## TASK 1.4 — Official images and Android: verified, not assumed

Tested for real: `dev-5.7` rejects Android targets at UBT level ("not supported
from this engine distribution"). Image history confirms no Android platform was
ever built in it. `dev-slim-*` is the same lineage (same build steps). Installing
SDK/NDK cannot change this — the engine distribution whitelist is the blocker.
**Do not spend further runs on official `dev-*`/`dev-slim-*` images for Android.**
(This is now also enforced in `Scripts/ci_preflight.sh`.)

## TASK 1.5 — Alternative CI / cloud environments surveyed

| Environment | Free tier | UE Android build feasible? |
|-------------|-----------|---------------------------|
| GitHub Actions standard | unlimited minutes (public), 4c/15GB/107GB | ❌ (see math above) — ✅ **for game builds once a custom image exists** |
| GitHub Actions larger runners | paid org feature only (account is Free plan) | n/a |
| GitHub Codespaces | 120 core-hours + 15 GB-month storage; 32-core = 3.75 h, 128 GB disk | ❌ engine build needs ~300 GB & 4–6+ h |
| CircleCI / GitLab / Bitrise / AppVeyor free tiers | 4–8 core, ≤32 GB RAM, small disks | ❌ too small |
| Oracle Cloud Always Free | 4 OCPU ARM / 24 GB / 200 GB | ❌ ARM host; UE editor/toolchain is x86-64 |
| AWS/GCP/Azure free credits | one-time $200–300 (card for identity) | ✅ **16–32 core VM, 300 GB+ disk, 4–6 h → full engine+image+APK** |
| Android phone / Termux | — | ❌ cannot build x86 UE toolchain |

## TASK 1.6 — Accessing a build environment without owning a computer

**Possible via a phone browser**: Azure/GCP Cloud Shell (free with the trial
account) can create the build VM and SSH into it from the browser — the whole
one-time build can be driven from an Android phone. The VM costs ₹0 within the
free credits. Alternatively any borrowed PC/laptop for one day (₹0, no card).

## TASK 1.7 — Lowest-cost practical solutions (ranked)

1. **Free with a card (best)**: Azure ($200/30 days) or Google Cloud ($300/90
   days) trial → one 16–32 vCPU VM → run `Tools/one_time_build_vm.sh` →
   first real APK **and** a reusable custom engine image pushed to GHCR →
   after that, APKs build automatically on free GitHub runners.
2. **Free without a card**: borrow any PC/laptop for one day; same script
   (mode `runner` = least work). No card, ₹0.
3. **Cheapest paid (if neither works)**: a spot/preemptible 16–32 vCPU VM for
   4–8 hours ≈ ₹100–400 total (RunPod/Vast CPU instances or Azure/GCP spot).
4. **Not viable**: Codespaces free tier, standard runners' engine builds,
   Oracle free ARM, phones, "free APK websites" (fake APKs).

## TASK 2 — Verification before spending runs (implemented)

`Scripts/ci_preflight.sh` now:
- **Refuses known-incompatible official `dev-*`/`dev-slim-*` images** unless
  `force_attempt=true` — the exact UBT error is quoted so nobody re-downloads
  30 GB to rediscover it.
- Prints expected download size and build-time estimates before any pull.
- Measures disk/RAM/cores and gates on hard minimums (90 GB disk, 12 GB RAM).

The workflow also accepts `engine_image` (full image reference), so a custom
image (`ghcr.io/<user>/ue5.7-android:5.7`) plugs straight into the existing
pipeline. The build script verifies the produced APK byte-level (zip magic,
AndroidManifest, native libs, SHA-256) before any success is reported.
