#!/usr/bin/env bash
# vim: set sw=4 sts=4 ts=4 et tw=80 :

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
    --pull \
    --build-arg HOST="${HOST}" \
    --build-arg CFLAGS="${CFLAGS}" \
    --rm \
    ${RUNNER_BUILD_JOBS:+--build-arg BUILD_JOBS="${RUNNER_BUILD_JOBS}"} \
    --tag paludis/exherbo-clang \
    .
