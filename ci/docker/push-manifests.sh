#!/usr/bin/env bash
# vim: set sw=4 sts=4 ts=4 et tw=80 :

# Points each IMAGE:TAG at the IMAGE:TAG-ARCH images that exist, so that an
# architecture whose image failed to build keeps its previous one. An IMAGE:TAG
# is left alone if that would drop an architecture it has now, as when it
# predates the per-architecture tags.

set -uo pipefail

if [[ $# -lt 2 ]]; then
    echo "USAGE: $0 'arch...' image:tag..." >&2
    exit 1
fi

read -r -a arches <<< "${1}"
shift

# uname -m's name for an architecture, as images name it
oci_arch() {
    case ${1} in
        x86_64) echo amd64 ;;
        aarch64) echo arm64 ;;
        *) echo "${1}" ;;
    esac
}

# The architectures an image has, or nothing if it doesn't exist
image_arches() {
    local output
    if output=$(docker buildx imagetools inspect "${1}" --format \
        '{{range .Manifest.Manifests}}{{if ne .Platform.Architecture "unknown"}}{{.Platform.Architecture}} {{end}}{{end}}' 2>&1); then
        echo "${output}"
    elif [[ ${output} == *": not found"* ]]; then
        echo
    elif [[ ${output} == *"can't evaluate field Manifests"* ]]; then
        docker buildx imagetools inspect "${1}" --format '{{.Image.Architecture}}'
    else
        echo "${output}" >&2
        return 1
    fi
}

update_image() {
    local image=${1} arch output current sources=() covered=()

    for arch in "${arches[@]}"; do
        if output=$(docker buildx imagetools inspect "${image}-${arch}" 2>&1); then
            sources+=( "${image}-${arch}" )
            covered+=( "$(oci_arch "${arch}")" )
        elif [[ ${output} == *": not found"* ]]; then
            echo "${image}-${arch} doesn't exist, leaving ${arch} out"
        else
            echo "${output}" >&2
            return 1
        fi
    done

    if [[ ${#sources[@]} -eq 0 ]]; then
        echo "No images for ${image}" >&2
        return 1
    fi

    current=$(image_arches "${image}") || return 1
    for arch in ${current}; do
        if [[ " ${covered[*]} " != *" ${arch} "* ]]; then
            echo "${image} has ${arch}, which would be dropped" >&2
            return 1
        fi
    done

    docker buildx imagetools create --tag "${image}" "${sources[@]}"
}

failed=0
for image in "$@"; do
    if ! update_image "${image}"; then
        echo "Not updating ${image}" >&2
        failed=1
    fi
done

exit ${failed}
