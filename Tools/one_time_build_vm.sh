#!/usr/bin/env bash
# ============================================================================
# one_time_build_vm.sh — one-time big-machine setup for REAL UE5.7 Android APK
# ============================================================================
# Run this ONCE on a capable Linux machine (16+ cores, 32+ GB RAM, 400+ GB
# free disk) — e.g. an Azure/GCP free-trial VM or a borrowed PC:
#
#   sudo bash one_time_build_vm.sh --mode runner \
#       --gh-user Rushi2013 --repo Unreal-game --token ghp_xxx
#
# Modes:
#   runner : builds the engine + FIRST APK here, then registers this machine
#            as a GitHub self-hosted runner ("unreal-android") so future APKs
#            build via the existing workflow (build_mode=native).
#   image  : builds the engine + FIRST APK here, then bakes a reusable engine
#            image and pushes it to ghcr.io/<user>/ue5.7-android:5.7 so future
#            APKs build on FREE GitHub-hosted runners with the custom image.
#
# Both modes upload the first APK to the repository's Releases page.
# Requires: Ubuntu 22.04/24.04, internet, and a GitHub PAT that can read
# EpicGames/UnrealEngine (Epic-linked) and push to the repo.
# ============================================================================
set -euo pipefail

MODE="runner"
GH_USER=""
REPO=""
TOKEN=""
IMAGE_TAG="ue5.7-android:5.7"
UE_VERSION="5.7"
NDK_VERSION="27.2.12479018"
ANDROID_API="android-33"

while [ $# -gt 0 ]; do
  case "$1" in
    --mode) MODE="$2"; shift 2;;
    --gh-user) GH_USER="$2"; shift 2;;
    --repo) REPO="$2"; shift 2;;
    --token) TOKEN="$2"; shift 2;;
    --image-tag) IMAGE_TAG="$2"; shift 2;;
    *) echo "Unknown arg: $1"; exit 2;;
  esac
done

[ -n "$GH_USER" ] && [ -n "$REPO" ] && [ -n "$TOKEN" ] || { echo "Need --gh-user, --repo, --token"; exit 2; }
SUDO=""; [ "$(id -u)" != "0" ] && SUDO="sudo"

echo "== Resource check (recommended: 16+ cores, 32+ GB RAM, 400+ GB disk) =="
CORES=$(nproc); RAM_GB=$(( $(grep MemTotal /proc/meminfo | awk '{print $2}') / 1024 / 1024 ))
DISK_GB=$(df --output=avail -BG / | tail -1 | tr -dc '0-9')
echo "cores=${CORES} ram=${RAM_GB}GB disk_free=${DISK_GB}GB"
[ "$CORES" -ge 8 ] || { echo "WARNING: <8 cores — the engine build will take many hours."; }
[ "$DISK_GB" -ge 250 ] || { echo "ERROR: need at least 250 GB free disk (400+ in image mode)."; exit 1; }

echo "== Installing base dependencies =="
$SUDO apt-get update -qq
$SUDO apt-get install -y -qq build-essential git git-lfs python3 unzip zip curl wget openjdk-21-jdk ca-certificates
git lfs install

echo "== Installing Android SDK ${ANDROID_API} + NDK ${NDK_VERSION} =="
export ANDROID_HOME="${ANDROID_HOME:-/opt/android-sdk}"
if [ ! -x "$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager" ]; then
  $SUDO mkdir -p "$ANDROID_HOME/cmdline-tools"
  curl -sL https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip -o /tmp/cmdline.zip
  $SUDO unzip -q /tmp/cmdline.zip -d "$ANDROID_HOME/cmdline-tools"
  $SUDO mv "$ANDROID_HOME/cmdline-tools/cmdline-tools" "$ANDROID_HOME/cmdline-tools/latest"
fi
yes | $SUDO "$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager" --licenses >/dev/null || true
$SUDO "$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager" "platforms;${ANDROID_API}" "build-tools;33.0.2" "ndk;${NDK_VERSION}"
export ANDROID_SDK_ROOT="$ANDROID_HOME"
export NDKROOT="$ANDROID_HOME/ndk/${NDK_VERSION}"
export JAVA_HOME="${JAVA_HOME:-$(dirname $(dirname $(readlink -f $(which javac))))}"

echo "== Cloning Unreal Engine ${UE_VERSION} (Epic source, ~10-40 GB download) =="
ENGINE_DIR="$HOME/UnrealEngine"
if [ ! -f "$ENGINE_DIR/Engine/Build/BatchFiles/RunUAT.sh" ]; then
  git clone --depth 1 -b "$UE_VERSION" \
    "https://x-access-token:${TOKEN}@github.com/EpicGames/UnrealEngine.git" "$ENGINE_DIR"
fi

echo "== Building engine host tools + Android support (2-6 hours) =="
cd "$ENGINE_DIR"
bash Setup.sh
bash GenerateProjectFiles.sh
bash Engine/Build/BatchFiles/Linux/Build.sh UnrealEditor Linux Development \
  -MaxParallelActions=$(( CORES > 8 ? 8 : CORES ))

echo "== Building the game: first REAL APK + warming Android engine modules =="
WORK="$HOME/Unreal-game"
[ -d "$WORK" ] || git clone "https://x-access-token:${TOKEN}@github.com/${GH_USER}/${REPO}.git" "$WORK"
cd "$WORK"
bash "$ENGINE_DIR/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
  -project="$WORK/CarDemo.uproject" -platform=Android -clientconfig=Development \
  -cook -build -stage -pak -package -archive -archivedirectory="$WORK/Artifacts" \
  -unattended -nop4 -utf8output
APK=$(find "$WORK/Artifacts" -name '*.apk' | head -1)
[ -n "$APK" ] || { echo "ERROR: no APK produced - check UAT logs above."; exit 1; }
echo "FIRST REAL APK: $APK ($(du -h "$APK" | cut -f1))"

echo "== Uploading APK to GitHub Releases =="
REL=$(curl -s -H "Authorization: Bearer $TOKEN" -H "Accept: application/vnd.github+json" \
  "https://api.github.com/repos/${GH_USER}/${REPO}/releases" \
  -d "{\"tag_name\":\"apk-$(date +%Y%m%d-%H%M)\",\"name\":\"CarDemo Android APK (Development)\",\"body\":\"Real APK built with UE ${UE_VERSION} (one-time VM build).\"}")
UPLOAD_URL=$(echo "$REL" | python3 -c "import json,sys;print(json.load(sys.stdin).get('upload_url','').split('{')[0])")
if [ -n "$UPLOAD_URL" ]; then
  curl -s -H "Authorization: Bearer $TOKEN" -H "Content-Type: application/vnd.android.package-archive" \
    --data-binary @"$APK" "${UPLOAD_URL}?name=$(basename "$APK")" | python3 -c "import json,sys;d=json.load(sys.stdin);print('uploaded:', d.get('browser_download_url') or d)"
fi

if [ "$MODE" = "runner" ]; then
  echo "== Registering this machine as GitHub self-hosted runner [unreal-android] =="
  RUNNER_DIR="$HOME/actions-runner"
  mkdir -p "$RUNNER_DIR" && cd "$RUNNER_DIR"
  if [ ! -f ./config.sh ]; then
    curl -sL https://github.com/actions/runner/releases/latest/download/actions-runner-linux-x64-$(curl -s https://api.github.com/repos/actions/runner/releases/latest | python3 -c "import json,sys;print(json.load(sys.stdin)['tag_name'].lstrip('v'))").tar.gz -o runner.tgz
    tar xzf runner.tgz
  fi
  REG_TOKEN=$(curl -s -X POST -H "Authorization: Bearer $TOKEN" -H "Accept: application/vnd.github+json" \
    "https://api.github.com/repos/${GH_USER}/${REPO}/actions/runners/registration-token" \
    | python3 -c "import json,sys;print(json.load(sys.stdin)['token'])")
  ./config.sh --url "https://github.com/${GH_USER}/${REPO}" --token "$REG_TOKEN" \
    --labels unreal-android --name "ue57-$(hostname)" --unattended --replace || true
  $SUDO ./svc.sh install
  $SUDO ./svc.sh start
  echo "Runner online. Build future APKs with the workflow:"
  echo "  Actions -> Unreal Android APK -> Run workflow"
  echo "  runner_label='self-hosted, unreal-android'  build_mode='native'"
  echo "  (set UE_ROOT=$ENGINE_DIR as a repository/runner environment variable)"

elif [ "$MODE" = "image" ]; then
  echo "== Baking reusable engine image for GHCR (needs ~2x engine size in disk) =="
  $SUDO docker --version >/dev/null || { $SUDO apt-get install -y -qq docker.io; }
  $SUDO docker rm -f ue57build 2>/dev/null || true
  $SUDO docker run -d --name ue57build ubuntu:22.04 sleep infinity
  $SUDO docker exec ue57build bash -c "apt-get update -qq && apt-get install -y -qq build-essential git git-lfs python3 unzip zip curl wget openjdk-21-jdk ca-certificates sudo"
  $SUDO docker cp "$ENGINE_DIR" ue57build:/home/ue4/UnrealEngine
  $SUDO docker exec ue57build bash -c "useradd -m ue4 && chown -R ue4:ue4 /home/ue4"
  $SUDO docker commit ue57build "ghcr.io/${GH_USER}/${IMAGE_TAG}"
  $SUDO docker rm -f ue57build
  printf '%s' "$TOKEN" | $SUDO docker login ghcr.io -u "$GH_USER" --password-stdin
  $SUDO docker push "ghcr.io/${GH_USER}/${IMAGE_TAG}"
  echo "Image pushed: ghcr.io/${GH_USER}/${IMAGE_TAG}"
  echo "Future APKs build on FREE GitHub runners:"
  echo "  Actions -> Unreal Android APK -> Run workflow"
  echo "  engine_image='ghcr.io/${GH_USER}/${IMAGE_TAG}'  build_mode='container'"
else
  echo "Unknown mode: $MODE"; exit 2
fi

echo ""
echo "ALL DONE. APK: $APK"
