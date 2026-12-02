# SSHole lab (CVE-2026-123158) — a real reproduction of the OpenSSH password
# authentication bypass on musl libc without PAM.
#
# Mechanism: non-PAM sshd hashes your password attempt with crypt() and compares
# the result to the account's /etc/shadow field. For an account whose field is
# just "*" (key-only / no password set), sshd borrows the $5$/$6$ salt of
# ANOTHER account. musl's crypt() returns the literal string "*" when the key is
# over 256 bytes long, so the "hash" of a 257–1024 byte password equals the "*"
# field and the login succeeds.
#
# Required (all of them): musl libc (Alpine) + OpenSSH < 10.6p2 on the non-PAM
# path + PasswordAuthentication yes + a target account with "*" in /etc/shadow +
# a second account with a real $5$/$6$ hash to donate the salt.
#
# Vulnerable version and account layout adapted from leonjza/sshhole-lab.
#
# AVAILABILITY: this downloads the PRE-FIX OpenSSH package (10.3_p1-r1; the 3.24
# fix is r2). Alpine's CDN keeps only the current revision per branch, so r1 may
# already be REMOVED. If the wget below 404s, the vulnerable package is gone from
# the mirror — run the upstream prebuilt image instead (see README, section
# "If the build can't fetch the vulnerable package").
#
# FOR LOCAL, AUTHORISED, EDUCATIONAL USE ONLY. Bind to loopback only.

FROM alpine:3.24.1

ARG ALPINE_MAIN_REPO=http://dl-cdn.alpinelinux.org/alpine/v3.24/main
ARG OPENSSH_VERSION=10.3_p1-r1

# Corporate TLS-inspecting proxies break apk/wget HTTPS with "certificate verify
# failed". apk verifies package signatures itself, so HTTP is safe for a lab.
RUN sed -i 's|https://|http://|g' /etc/apk/repositories

# Fetch and install the exact pre-fix OpenSSH package set. The split packages
# have exact-version interdependencies, so all three are pinned to one revision.
RUN set -eux; \
    arch="$(apk --print-arch)"; \
    apk update; \
    for p in openssh-server-pam openssh-server-common openssh-keygen; do \
      wget -O "/tmp/$p.apk" "${ALPINE_MAIN_REPO}/${arch}/${p}-${OPENSSH_VERSION}.apk"; \
    done; \
    apk add \
      /tmp/openssh-server-pam.apk \
      /tmp/openssh-server-common.apk \
      /tmp/openssh-keygen.apk; \
    rm /tmp/*.apk; \
    ssh-keygen -A

# Vulnerable config: password auth on, and UsePAM no so sshd takes the raw
# crypt() comparison path (the "without PAM" condition) on this PAM build.
RUN set -eux; \
    { printf '%s\n' 'PasswordAuthentication yes' 'UsePAM no'; cat /etc/ssh/sshd_config; } > /tmp/sshd_config; \
    mv /tmp/sshd_config /etc/ssh/sshd_config

# Two accounts make the bug fire:
#   alpine     — the TARGET: shadow field forced to "*" (key-only / no password).
#   authsource — the salt DONOR: a real password hash sshd borrows the salt from.
#                Its password is throwaway; it is never the account you log in to.
RUN set -eux; \
    adduser -D alpine; \
    sed -i 's/^alpine:[^:]*:/alpine:*:/' /etc/shadow; \
    adduser -D authsource; \
    printf '%s\n' 'authsource:lab-only-throwaway' | chpasswd

# Empirical crypt() probe: shows the root cause from inside the target's libc.
COPY check_crypt.c /root/check_crypt.c
RUN set -eux; \
    apk add --no-cache --virtual .build gcc musl-dev; \
    cc -O2 -o /usr/local/bin/check_crypt /root/check_crypt.c; \
    apk del .build

EXPOSE 22
# sshd.pam is the binary from openssh-server-pam; UsePAM no keeps it on the
# vulnerable crypt path. -e logs auth attempts to stderr (docker logs).
CMD ["/usr/sbin/sshd.pam", "-D", "-e"]
