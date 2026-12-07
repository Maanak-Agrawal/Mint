#!/bin/bash

SOURCE="${BASH_SOURCE[0]}"

while [ -L "$SOURCE" ]; do
    DIR="$(cd -P "$(dirname "$SOURCE")" && pwd)"
    SOURCE="$(readlink "$SOURCE")"

    [[ "$SOURCE" != /* ]] && SOURCE="$DIR/$SOURCE"
done

ROOT="$(cd -P "$(dirname "$SOURCE")" && pwd)"

export PYTHONPATH="$ROOT"

if [ ! -x "$ROOT/.venv/bin/python" ]; then
    echo "Mint CLI environment not found. Run: python3 -m venv .venv" >&2
    exit 1
fi

cd "$ROOT" || exit 1

"$ROOT/.venv/bin/python" -m tooling "$@"
