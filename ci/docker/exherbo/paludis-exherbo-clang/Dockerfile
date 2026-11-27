FROM exherbo/exherbo-x86_64-pc-linux-gnu-gcc-base:latest
MAINTAINER Heiko Becker <heirecka@exherbo.org>

# Build generic binaries
COPY ./config/bashrc /etc/paludis/bashrc

# Switch to option.conf.d layout
RUN rm /etc/paludis/options.conf \
    && mkdir /etc/paludis/options.conf.d

COPY ./config/options/* /etc/paludis/options.conf.d/

ARG BUILD_JOBS=4
RUN echo "*/* BUILD_OPTIONS: jobs=${BUILD_JOBS}" > /etc/paludis/options.conf.d/00_build_options.conf

COPY ./config/sets/paludis-deps.conf /etc/paludis/sets/

# paludis wants paludisbuild in the group that owns /dev/tty. Under rootless
# Docker the device is the host's, shows as the overflow group and can't be
# chgrp'd, so join whichever group it shows as instead. It's mode 0666, so
# this only quietens paludis's check.
RUN if ! chgrp tty /dev/tty 2>/dev/null; then \
        tty_gid=$(stat -c %g /dev/tty); \
        getent group "${tty_gid}" >/dev/null || groupadd -g "${tty_gid}" host-tty || true; \
        gpasswd -a paludisbuild "$(getent group "${tty_gid}" | cut -d: -f1)" >/dev/null || true; \
    fi \
    && eclectic env update \
    && source /etc/profile \
    && cave resolve -1z repository/{media,net,pyro,python,rust,scientific,x11} -x \
    && cave sync \
    && cave generate-metadata \
    && cave resolve \
            --execute \
            --preserve-world \
            --complete \
            --keep-targets if-same \
            --keep if-same \
            --permit-old-version "*/*" \
            --permit-downgrade "*/*" \
            --recommendations ignore \
            --suggestions ignore \
            paludis-deps
RUN eclectic c++ set clang \
    && eclectic cc set clang \
    && eclectic cpp set clang

# Clean up
RUN rm -fr \
        /var/log/paludis* \
        /var/cache/paludis/distfiles/* \
        /var/tmp/paludis/build/*

# Add non-privileged user
RUN useradd -M builder
USER builder
