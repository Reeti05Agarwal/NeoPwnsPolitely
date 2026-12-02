# SSHole lab — an SSH server set up with the conditions the advisory describes.
#
#   * Alpine base  -> musl libc (not glibc)
#   * openssh-server as Alpine ships it -> built WITHOUT PAM
#   * password authentication enabled
#   * root left LOCKED: its /etc/shadow field is "*" (no password should match)
#   * bob is a NEGATIVE CONTROL: a normal account with a real SHA-512 hash
#
# This image sets up the *conditions*. Whether an oversized password actually
# bypasses authentication depends on the exact musl + OpenSSH version behaviour
# on this base image — see README.md, and run check_crypt inside the container
# to see what this libc's crypt() really does. Bind to loopback only.
#
# FOR LOCAL, AUTHORISED, EDUCATIONAL USE ONLY.

FROM alpine:3.19

# Some networks (corporate TLS-inspecting proxies) break apk's HTTPS fetch with
# a "certificate verify failed" error. apk verifies package signatures itself,
# so fetching over plain HTTP is safe for this throwaway lab and sidesteps the
# intercepted TLS. If HTTP is also blocked, trust your org's root CA instead —
# see README.md ("Behind a corporate TLS proxy?").
RUN sed -i 's|https://|http://|g' /etc/apk/repositories

RUN apk add --no-cache openssh-server shadow \
 && ssh-keygen -A

# Password auth on; root login permitted; no PAM (Alpine's sshd has no PAM anyway).
RUN sed -i \
      -e 's/^#\?PasswordAuthentication.*/PasswordAuthentication yes/' \
      -e 's/^#\?PermitRootLogin.*/PermitRootLogin yes/' \
      -e 's/^#\?UsePAM.*/UsePAM no/' \
      /etc/ssh/sshd_config

# Lock root: put "*" in its shadow password field. A locked account is meant to
# be unreachable by any password — that guarantee is exactly what SSHole breaks.
RUN sed -i 's#^root:[^:]*:#root:*:#' /etc/shadow

# Negative control: bob has a real password. The oversized string must NOT log
# him in — his field holds a genuine $6$ hash, which never equals a sentinel.
RUN adduser -D bob \
 && echo 'bob:correcthorse' | chpasswd

# Optional: the empirical crypt() checker, so you can test from inside the image.
COPY check_crypt.c /root/check_crypt.c
RUN apk add --no-cache --virtual .build gcc musl-dev \
 && cc -O2 -o /usr/local/bin/check_crypt /root/check_crypt.c \
 && apk del .build

EXPOSE 22
# -e sends sshd logs to stderr so `docker logs sshole-lab` shows auth attempts.
CMD ["/usr/sbin/sshd", "-D", "-e"]
