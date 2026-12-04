# Only published for amd64, but only its tree is used
FROM --platform=linux/amd64 gentoo/portage:latest AS portage
FROM gentoo/stage3:latest

# copy the entire portage volume in
COPY --from=portage /var/db/repos/gentoo /var/db/repos/gentoo

COPY ./config/package.use /etc/portage/package.use/use.conf
COPY ./config/package.mask /etc/portage/package.mask/mask.conf
COPY ./config/package.accept_keywords /etc/portage/package.accept_keywords/keywords.conf
COPY ./config/sets/paludis-deps /etc/portage/sets/
COPY ./config/profile/use.stable.mask /etc/portage/profile/

RUN emerge --getbinpkg --update --newuse --deep -v @world \
    && emerge --getbinpkg --update --newuse --deep -v @paludis-deps \
    && rm -rf /var/db/repos/*

# Unprivileged user
RUN useradd -M builder
USER builder
