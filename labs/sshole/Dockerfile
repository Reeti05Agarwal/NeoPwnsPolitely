# SSHole lab (CVE-2026-123158) — OpenSSH password auth bypass on musl without PAM.
#
# Alpine's CDN keeps only the current package revision per branch, and the fixed
# OpenSSH (10.3_p1-r2) has superseded the vulnerable 10.3_p1-r1 — so the pre-fix
# package can no longer be fetched with apk (it 404s). The only reliable source
# of the vulnerable binary now is the upstream prebuilt reproduction image, so we
# base off it and add the check_crypt probe on top. The result is identical to
# upstream (target user `alpine` with a "*" shadow field, `authsource` salt
# donor, OpenSSH 10.3_p1-r1 on the non-PAM path, sshd on :22) plus check_crypt.
#
# This bakes a dependency on a third-party image into the build; you can read its
# source at https://github.com/leonjza/sshhole-lab before building.
#
# FOR LOCAL, AUTHORISED, EDUCATIONAL USE ONLY. Bind to loopback only.

FROM ghcr.io/leonjza/sshhole-lab:latest

# Build the empirical crypt() probe into the image. apk over HTTP dodges
# TLS-inspecting proxies (see README); packages are still signature-verified.
COPY check_crypt.c /root/check_crypt.c
RUN sed -i 's|https://|http://|g' /etc/apk/repositories \
 && apk add --no-cache --virtual .build gcc musl-dev \
 && cc -O2 -o /usr/local/bin/check_crypt /root/check_crypt.c \
 && apk del .build

# CMD, EXPOSE and the account layout are inherited from the base image
# (sshd.pam -D -e on port 22).
