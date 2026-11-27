#!/usr/bin/env bash
# vim: set sw=4 sts=4 ts=4 et tw=80 :

docker build \
    --no-cache \
    --pull \
    --rm \
    ${RUNNER_BUILD_JOBS:+--build-arg BUILD_JOBS="${RUNNER_BUILD_JOBS}"} \
    --tag paludis/exherbo-clang \
    .
