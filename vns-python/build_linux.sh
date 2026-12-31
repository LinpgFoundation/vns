#!/bin/bash
# Build the wheel for Linux, which needs to be done inside a manylinux image, because a wheel does not work on systems that
# are older than the one that it was built on:
# docker run --rm -v "$PWD:/vns" -w /vns quay.io/pypa/manylinux_2_28_x86_64 bash vns-python/build_linux.sh 3.15
set -euo pipefail

TAG="cp${1//./}"
PLATFORM="linux_$(uname -m)"
export PATH="/opt/python/$TAG-$TAG/bin:$PATH"

pip install linpgtoolbox wheel
linpgtb --compile vns-python
linpgtb --pack vns-python

# linpgtb only renames the wheel to manylinux2014, without checking whether that is true or changing the tags inside of it.
# So change the name back, add the correct tags, then let auditwheel find out which systems it really works with
cd vns-python/dist
NAME="$(basename ./*.whl)"
ORIGINAL_NAME="${NAME%-*-*-*}-py3-none-any.whl"
mv "$NAME" "$ORIGINAL_NAME"
wheel tags --remove --python-tag "$TAG" --abi-tag "$TAG" --platform-tag "$PLATFORM" "$ORIGINAL_NAME"
auditwheel repair --wheel-dir . ./*-"$PLATFORM".whl
rm ./*-"$PLATFORM".whl
