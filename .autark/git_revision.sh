#!/bin/sh
# Resolves the source revision for builds inside and outside a Git working tree.
set -eu

rev=$(git rev-parse --short HEAD 2>/dev/null || printf archive)
autark set "GIT_REVISION=$rev"
