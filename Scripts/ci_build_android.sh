#!/usr/bin/env bash
# Runs the REAL Unreal Automation Tool BuildCookRun for Android and verifies
# that a genuine APK was produced. Writes .build_status for the workflow's
# final honest-status step. Never reports success without a verified APK.
#
# Env inputs:
#   BUILD_MODE   : container | native
#   BUILD_CONFIG : Development | DebugGame | Shipping
#   UE_IMAGE     : container image (container mode)
#   ENGINE_ROOT  : engine installation (native mode)
set -uo pipefail

MODE="${BUILD_MODE:-container}"
CONFIG="${BUILD_CONFIG:-Development}"
IMAGE="${UE_IMAGE:-ghcr.io/epicgames/unreal-engine:dev-5.7}"
WORKDIR="${GITHUB_WORKSPACE:-$(pwd)}"
ARTIFACT_DIR="${WORKDIR}/Artifacts"

STATUS_FILE="${WORKDIR}/.build_status"
fail() {
  echo "BUILD FAILED: $1"
  echo "FAILED $1" > "$STATUS_FILE"
  exit 1
}

echo "== Real Unreal Android build =="
echo "mode=${MODE} config=${CONFIG} image=${IMAGE}"
mkdir -p "$ARTIFACT_DIR"

if [ "$MODE" = "container" ]; then
  PROJECT_PATH="/workspace/CarDemo.uproject"
  ARCHIVE_PATH="/workspace/Artifacts"
else
  PROJECT_PATH="${WORKDIR}/CarDemo.uproject"
  ARCHIVE_PATH="${ARTIFACT_DIR}"
fi

UAT_ARGS=(
  BuildCookRun
  "-project=${PROJECT_PATH}"
  -platform=Android
  "-clientconfig=${CONFIG}"
  -cook -build -stage -pak -package -archive
  "-archivedirectory=${ARCHIVE_PATH}"
  -unattended -nop4 -utf8output
)
if [ "$MODE" = "container" ]; then
  UAT_ARGS+=("-abslog=/workspace/Saved/Logs/UAT-Android.log")
fi
echo "UAT command: RunUAT.sh ${UAT_ARGS[*]}"

if [ "$MODE" = "container" ]; then
  command -v docker >/dev/null 2>&1 || fail "Docker not available for container build."

  # The image runs as user 'ue4'; make the mounted workspace writable for it.
  mkdir -p "${WORKDIR}/Saved/Logs"
  chmod -R a+rwX "${WORKDIR}" 2>/dev/null || true

  # GHCR auth must already have happened (workflow step).
  MOUNTS=(-v "${WORKDIR}:/workspace")
  ENVS=()
  if [ -n "${ANDROID_HOME:-}" ] && [ -d "${ANDROID_HOME}" ]; then
    MOUNTS+=(-v "${ANDROID_HOME}:${ANDROID_HOME}:ro")
    ENVS+=(-e "ANDROID_HOME=${ANDROID_HOME}" -e "ANDROID_SDK_ROOT=${ANDROID_HOME}")
    if [ -z "${NDKROOT:-}" ]; then
      NDKROOT_CAND=$(ls -d "${ANDROID_HOME}/ndk"/*/ 2>/dev/null | sort -V | tail -1)
      if [ -n "$NDKROOT_CAND" ]; then
        ENVS+=(-e "NDKROOT=${NDKROOT_CAND%/}" -e "ANDROID_NDK_ROOT=${NDKROOT_CAND%/}")
      fi
    else
      ENVS+=(-e "NDKROOT=${NDKROOT}" -e "ANDROID_NDK_ROOT=${NDKROOT}")
    fi
  fi
  if [ -n "${JAVA_HOME:-}" ] && [ -d "${JAVA_HOME}" ]; then
    MOUNTS+=(-v "${JAVA_HOME}:${JAVA_HOME}:ro")
    ENVS+=(-e "JAVA_HOME=${JAVA_HOME}")
  fi

  set +e
  docker run --rm \
    "${MOUNTS[@]}" \
    "${ENVS[@]}" \
    -w /workspace \
    --entrypoint /bin/bash \
    "$IMAGE" -lc "
      set -eo pipefail
      ENGINE=/home/ue4/UnrealEngine
      if [ ! -f \"\$ENGINE/Engine/Build/BatchFiles/RunUAT.sh\" ]; then
        echo 'RunUAT.sh not found in image at /home/ue4/UnrealEngine/Engine/Build/BatchFiles/'
        find / -maxdepth 5 -name 'RunUAT.sh' 2>/dev/null | head -5
        exit 42
      fi
      \"\$ENGINE/Engine/Build/BatchFiles/RunUAT.sh\" ${UAT_ARGS[*]}
    "
  RC=$?
  set -e
  [ "$RC" -eq 0 ] || fail "BuildCookRun exited with code ${RC}. See the build log and the uploaded logs artifact for the exact Unreal error."

elif [ "$MODE" = "native" ]; then
  ENGINE="${ENGINE_ROOT:-}"
  [ -n "$ENGINE" ] || fail "ENGINE_ROOT not set (preflight should have resolved it)."
  UAT="$ENGINE/Engine/Build/BatchFiles/RunUAT.sh"
  [ -f "$UAT" ] || fail "RunUAT.sh not found at $UAT."

  set +e
  "$UAT" "${UAT_ARGS[@]}"
  RC=$?
  set -e
  [ "$RC" -eq 0 ] || fail "BuildCookRun exited with code ${RC}. See the build log and the uploaded logs artifact for the exact Unreal error."
else
  fail "Unknown BUILD_MODE '${MODE}'."
fi

# ---- Verify a REAL APK exists --------------------------------------------
echo ""
echo "== Verifying packaged APK =="
APK=$(find "$ARTIFACT_DIR" -type f -name '*.apk' | head -1)
[ -n "$APK" ] || fail "BuildCookRun finished but produced no .apk under ${ARTIFACT_DIR}."

MAGIC=$(head -c 2 "$APK" | od -An -c | tr -d ' \n')
case "$MAGIC" in
  *P*K*) echo "APK zip magic OK" ;;
  *) fail "File ${APK} is not a valid zip/APK (magic='${MAGIC}')." ;;
esac

if command -v unzip >/dev/null 2>&1; then
  LISTING=$(unzip -l "$APK" 2>/dev/null)
  echo "$LISTING" | grep -q "AndroidManifest.xml" || fail "APK is missing AndroidManifest.xml - not a real Android package."
  echo "$LISTING" | grep -q "lib/" || fail "APK contains no native libraries (lib/) - a real Unreal APK contains libUE-*.so."
fi

SIZE=$(stat -c %s "$APK" 2>/dev/null || stat -f %z "$APK")
SHA=$(sha256sum "$APK" | awk '{print $1}')
echo "APK:       ${APK}"
echo "Size:      ${SIZE} bytes ($((SIZE / 1024 / 1024)) MB)"
echo "SHA-256:   ${SHA}"

if [ -n "${GITHUB_STEP_SUMMARY:-}" ]; then
  {
    echo "## Real APK produced"
    echo "- Path: \`${APK}\`"
    echo "- Size: $((SIZE / 1024 / 1024)) MB (${SIZE} bytes)"
    echo "- SHA-256: \`${SHA}\`"
    echo "- Config: ${CONFIG}"
  } >> "${GITHUB_STEP_SUMMARY}"
fi

echo "SUCCESS ${APK}" > "$STATUS_FILE"
echo ""
echo "BUILD SUCCEEDED: ${APK}"
exit 0
