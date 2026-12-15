#!/usr/bin/env bash
set -e

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if ! docker image inspect libstm32-builder >/dev/null 2>&1; then
    echo "[Docker] Building image libstm32-builder..."
    docker build -t libstm32-builder "$REPO_ROOT"
fi

docker run --rm \
    --user "$(id -u):$(id -g)" \
    -v "$REPO_ROOT:/libstm32" \
    -v "$PWD:/project" \
    -w /project \
    libstm32-builder make "$@"
