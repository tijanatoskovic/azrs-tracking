#!/bin/bash

set -e

ENGINE=${ENGINE:-"podman"}
IMAGE_NAME=${IMAGE_NAME:-"git_mosaic"}
VERSION=${VERSION:-"latest"}
CONTAINER_NAME=${CONTAINER_NAME:-$IMAGE_NAME}

PROJECT_ROOT=${1:-"."}

$ENGINE build -t "$IMAGE_NAME"/build:"$VERSION" "$PROJECT_ROOT" --file "containerfiles/build.Containerfile"
$ENGINE build -t "$IMAGE_NAME":"$VERSION"       "$PROJECT_ROOT" --file "containerfiles/GitMosaic.Containerfile"

$ENGINE create \
  -e WAYLAND_DISPLAY="$WAYLAND_DISPLAY" \
  -v /run/user/1000/wayland-0:/run/user/1000/wayland-0 \
  -e XDG_RUNTIME_DIR=/run/user/1000 \
  -v "$HOME":/root \
  --ipc host \
  --name "$CONTAINER_NAME" "$IMAGE_NAME":"$VERSION"
