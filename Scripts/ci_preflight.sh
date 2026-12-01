#!/usr/bin/env bash
# Preflight for the REAL Unreal Android build.
# Fails with an exact, actionable message when the runner physically cannot
# run a genuine Unreal Engine Android build. Never fakes success.
#
# Env inputs:
#   BUILD_MODE     : container | native
#   FORCE_ATTEMPT  : true | false  (bypass the hard resource checks)
#   ENGINE_TAG     : ghcr.io/epicgames/unreal-engine tag (container mode)
set -u

MODE="${BUILD_MODE:-container}"
FORCE="${FORCE_ATTEMPT:-false}"
WORKDIR="${GITHUB_WORKSPACE:-.}"

AVAIL_KB=$(df --output=avail -k "$WORKDIR" 2>/dev/null | tail -1 | tr -dc '0-9')
AVAIL_GB=$(( ${AVAIL_KB:-0} / 1024 / 1024 ))
RAM_KB=$(grep MemTotal /proc/meminfo 2>/dev/null | awk '{print $2}')
RAM_GB=$(( ${RAM_KB:-0} / 1024 / 1024 ))
CORES=$(nproc 2>/dev/null || echo 0)

echo "== Unreal Android build preflight =="
echo "mode=${MODE} force=${FORCE} engine_tag=${ENGINE_TAG:-dev-5.7}"
echo "resources: ${AVAIL_GB} GB free disk, ${RAM_GB} GB RAM, ${CORES} cores"

fail() {
  echo ""
  echo "########################################################"
  echo "# REAL BUILD NOT POSSIBLE ON THIS RUNNER               #"
  echo "########################################################"
  echo "$1"
  echo "FAILED $1" > "${GITHUB_WORKSPACE:-.}/.build_status"
  exit 1
}

if [ "$MODE" = "container" ]; then
  command -v docker >/dev/null 2>&1 || fail "BUILD_MODE=container but Docker is not installed on this runner.
Use a runner with Docker, or use BUILD_MODE=native with a local Unreal Engine installation."

  docker info >/dev/null 2>&1 || fail "Docker daemon is not reachable on this runner."

  # Refuse images that are KNOWN to be incompatible with Android targets.
  # Verified 2026-12-01 (run 46630028610): official dev-5.7 fails with
  #   'The Android platform is not supported from this engine distribution.'
  # Do not re-download 21-30 GB to rediscover this.
  case "${UE_IMAGE:-}" in
    ghcr.io/epicgames/unreal-engine:dev*)
      if [ "$FORCE" != "true" ]; then
        fail "REFUSING KNOWN-INCOMPATIBLE IMAGE: ${UE_IMAGE}
Verified real-build failure (2026-12-01):
  UnrealBuildTool: 'The Android platform is not supported from this engine
  distribution.' The official Epic dev/dev-slim images contain a Linux editor
  only - installing the Android SDK does NOT add Android target support.

Use an engine image built WITH Android support instead:
  - workflow input engine_image=ghcr.io/<you>/ue5.7-android:5.7 (built once via
    Tools/one_time_build_vm.sh --mode image), or
  - build_mode=native on a runner whose engine has the Android component.
See docs/INVESTIGATION.md. To override anyway: force_attempt=true."
      fi
      ;;
  esac

  echo ""
  echo "Estimated cost of this build:"
  echo "  - Image download: ~22-33 GB compressed (10-25 min on a fast link)"
  echo "  - Game build+cook+package: 20-90 min after image pull"
  echo "  - Total disk peak: image unpacked + ~15-30 GB build scratch"

  NEED_GB=90
  if [ "$AVAIL_GB" -lt "$NEED_GB" ] && [ "$FORCE" != "true" ]; then
    fail "Insufficient disk space for a genuine Unreal Engine Android build.
Measured free disk: ${AVAIL_GB} GB. Hard minimum: ${NEED_GB} GB (200+ GB recommended).

Exact breakdown:
  - ghcr.io/epicgames/unreal-engine:${ENGINE_TAG:-dev-5.7} is ~30 GB compressed, ~48-66 GB unpacked
  - Android SDK/NDK + JDK add several GB
  - cook output, staged content, pak files and DDC caches need ~15-30 GB
GitHub-hosted runners typically expose ~85 GB free (a bit more after the disk
reclaim step); the full engine image plus a cook/build usually needs 100-250 GB.
A GitHub-hosted runner can therefore only succeed in the most favorable cases.

Compatible options (see docs/BUILD.md):
  1. Self-hosted runner with >= 250 GB free disk, >= 32 GB RAM, Docker, labels
     [self-hosted, unreal-android] - re-run this workflow with runner_label input.
  2. A GitHub larger hosted runner (paid org feature) with >= 250 GB disk.
  3. A rented cloud VM (8-16 vCPU / 64 GB RAM / 300 GB SSD) registered as a
     self-hosted runner for a one-off build.

To attempt anyway: set workflow input force_attempt=true (optionally with
reclaim_disk=true on GitHub-hosted runners)."
  fi
fi

if [ "$MODE" = "native" ]; then
  FOUND_ENGINE=""
  for CAND in "${UE_ROOT:-}" "${UNREAL_ENGINE_ROOT:-}" /opt/UnrealEngine "$HOME/UnrealEngine" /home/ue4/UnrealEngine; do
    if [ -n "${CAND}" ] && [ -f "${CAND}/Engine/Build/BatchFiles/RunUAT.sh" ]; then
      FOUND_ENGINE="${CAND}"
      break
    fi
  done
  for GLOB in "/Users/Shared/Epic Games"/UE_* "/opt"/UE_*; do
    if [ -f "${GLOB}/Engine/Build/BatchFiles/RunUAT.sh" ]; then
      FOUND_ENGINE="${GLOB}"
      break
    fi
  done

  if [ -z "$FOUND_ENGINE" ] && [ "$FORCE" != "true" ]; then
    fail "BUILD_MODE=native but no Unreal Engine installation was found.
Searched: \$UE_ROOT, \$UNREAL_ENGINE_ROOT, /opt/UnrealEngine, ~/UnrealEngine,
/Users/Shared/Epic Games/UE_*, /opt/UE_*
Set the UE_ROOT environment variable (runner env or job env) to your UE 5.x
installation containing Engine/Build/BatchFiles/RunUAT.sh."
  fi

  if [ -n "$FOUND_ENGINE" ]; then
    echo "ENGINE_ROOT=${FOUND_ENGINE}" >> "${GITHUB_ENV:-/dev/null}"
    echo "Unreal Engine found at: ${FOUND_ENGINE}"
  fi

  NEED_GB=45
  if [ "$AVAIL_GB" -lt "$NEED_GB" ] && [ "$FORCE" != "true" ]; then
    fail "Insufficient disk space for the Android build: ${AVAIL_GB} GB free, ${NEED_GB} GB minimum."
  fi

  if [ -z "${ANDROID_HOME:-}${ANDROID_SDK_ROOT:-}" ] && [ "$FORCE" != "true" ]; then
    fail "Android SDK not found (ANDROID_HOME / ANDROID_SDK_ROOT unset).
Install the Android SDK + NDK and set ANDROID_HOME, NDKROOT and JAVA_HOME on the runner."
  fi
fi

if [ "$RAM_GB" -lt 12 ] && [ "$FORCE" != "true" ]; then
  fail "Insufficient RAM: ${RAM_GB} GB available, 12 GB minimum (32 GB recommended) for Unreal cook/build."
fi

echo ""
echo "PREFLIGHT PASSED - the real BuildCookRun will now be attempted."
exit 0
