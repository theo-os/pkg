#!/usr/bin/env bash
# vim: set sw=4 sts=4 ts=4 et tw=80 :

# latest = current stable versions
# next = all testing versions unmasked
IMAGE_VERSION=${1:-latest}

PYTHON_ABI=3.14

if [[ ${IMAGE_VERSION} == "latest" ]]; then
    DEPENDENCY_VERSIONS="stable"
elif [[ ${IMAGE_VERSION} == "next" ]]; then
    DEPENDENCY_VERSIONS="testing broken"
    PYTHON_ABI=3.14
else
    echo "Unknown image version, use 'latest' or 'next'"
    exit 1
fi

# Exherbo's triplet and generic CFLAGS for this architecture, as its stages use
case $(uname -m) in
    x86_64)
        HOST=x86_64-pc-linux-gnu
        CFLAGS="-march=x86-64 -mtune=generic -O2 -pipe"
        ;;
    aarch64)
        HOST=aarch64-unknown-linux-gnueabi
        CFLAGS="-march=armv8-a -O2 -pipe"
        ;;
    *)
        echo "Unsupported architecture $(uname -m)" >&2
        exit 1
        ;;
esac

docker build \
    --no-cache \
    --rm \
    --pull \
    --build-arg HOST="${HOST}" \
    --build-arg CFLAGS="${CFLAGS}" \
    --build-arg DEPENDENCY_VERSIONS="${DEPENDENCY_VERSIONS}" \
    --build-arg PYTHON_ABI="${PYTHON_ABI}" \
    ${RUNNER_BUILD_JOBS:+--build-arg BUILD_JOBS="${RUNNER_BUILD_JOBS}"} \
    --tag paludis/exherbo-gcc:${IMAGE_VERSION} \
    .
