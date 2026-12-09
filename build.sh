#!/usr/bin/env bash
set -e

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REL_DIR="$(realpath --relative-to="$REPO_ROOT" "$PWD")"

if [ "$REL_DIR" = "." ]; then
    WORK_DIR="/workspace"
else
    WORK_DIR="/workspace/$REL_DIR"
fi

if ! docker image inspect libstm32-builder >/dev/null 2>&1; then
    echo "[Docker] Building image libstm32-builder..."
    docker build -t libstm32-builder "$REPO_ROOT"
fi

docker run --rm \
    --user "$(id -u):$(id -g)" \
    -v "$REPO_ROOT:/workspace" \
    -w "$WORK_DIR" \
    libstm32-builder make "$@"
