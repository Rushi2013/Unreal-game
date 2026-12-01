#!/usr/bin/env bash
# Reports build-environment resources relevant to a real Unreal Engine Android build.
# Never fails the job - it only reports. Used by .github/workflows/unreal-android-build.yml
set -u

echo "=== Runner resources ==="
echo "OS: $(uname -a)"
echo "CPU cores: $(nproc 2>/dev/null || echo '?')"
echo
echo "--- memory ---"
free -h 2>/dev/null || echo "free not available"
echo
echo "--- disk ---"
df -h . 2>/dev/null
AVAIL_KB=$(df --output=avail -k . 2>/dev/null | tail -1 | tr -dc '0-9')
AVAIL_GB=$(( ${AVAIL_KB:-0} / 1024 / 1024 ))
echo "Free disk on workspace volume: ~${AVAIL_GB} GB"

echo
echo "=== Unreal Engine search ==="
FOUND_ENGINE=""
for CAND in "${UE_ROOT:-}" "${UNREAL_ENGINE_ROOT:-}" /opt/UnrealEngine "$HOME/UnrealEngine" /home/ue4/UnrealEngine; do
  if [ -n "${CAND}" ] && [ -f "${CAND}/Engine/Build/BatchFiles/RunUAT.sh" ]; then
    FOUND_ENGINE="${CAND}"
    break
  fi
done
for GLOB in "/Users/Shared/Epic Games"/UE_* "/opt"/UE_* "/home/user"/UE_*; do
  if [ -f "${GLOB}/Engine/Build/BatchFiles/RunUAT.sh" ]; then
    FOUND_ENGINE="${GLOB}"
    break
  fi
done
if [ -n "${FOUND_ENGINE}" ]; then
  echo "Unreal Engine found at: ${FOUND_ENGINE}"
else
  echo "No Unreal Engine installation found on this runner."
  echo "Real builds need either: (a) a self-hosted runner with UE installed,"
  echo "(b) a runner with Docker + the ghcr.io/epicgames/unreal-engine image, or"
  echo "(c) a larger hosted runner with >= 250 GB disk and >= 32 GB RAM."
fi

echo
echo "=== Android SDK / NDK / JDK ==="
echo "ANDROID_HOME=${ANDROID_HOME:-<unset>}"
echo "ANDROID_SDK_ROOT=${ANDROID_SDK_ROOT:-<unset>}"
echo "NDKROOT=${NDKROOT:-<unset>}"
echo "JAVA_HOME=${JAVA_HOME:-<unset>}"
if [ -n "${ANDROID_HOME:-}" ] && [ -d "${ANDROID_HOME}" ]; then
  echo "SDK packages:"
  ls "${ANDROID_HOME}" 2>/dev/null | head -20
  ls "${ANDROID_HOME}/ndk" 2>/dev/null || echo "(no ndk directory)"
fi
java -version 2>&1 | head -3 || echo "java not found"

echo
echo "=== Docker ==="
docker --version 2>/dev/null || echo "docker not available"
docker info --format '{{.ServerVersion}}' 2>/dev/null && echo "(docker daemon reachable)" || echo "(docker daemon NOT reachable)"

echo
echo "=== Unreal Android build requirements (reference) ==="
echo "- Disk: >= 250 GB free is comfortable; hard minimum ~90 GB (engine image + Android toolchain + cook output)."
echo "- RAM:  >= 32 GB recommended (cook + UnrealBuildTool), 16 GB is very tight."
echo "- Images: ghcr.io/epicgames/unreal-engine dev-<ver> (~30 GB compressed / ~60 GB unpacked)"
echo "          dev-slim images are smaller but may lack Android target-platform modules."
echo "- Standard GitHub-hosted runners (~22 GB free disk) CANNOT hold these images."

# Publish a summary on GitHub Actions if available.
if [ -n "${GITHUB_STEP_SUMMARY:-}" ]; then
  {
    echo "## Build environment report"
    echo "- Free disk: ~${AVAIL_GB} GB"
    echo "- CPU cores: $(nproc 2>/dev/null || echo '?')"
    echo "- Unreal Engine: ${FOUND_ENGINE:-NOT FOUND}"
    echo "- Docker: $(docker --version 2>/dev/null || echo 'not available')"
  } >> "${GITHUB_STEP_SUMMARY}"
fi

exit 0
