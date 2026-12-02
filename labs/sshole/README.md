# SSHole lab (CVE-2026-123158)

A throwaway lab for the post **[SSHole: when a 300-character password is the
password](../../content/blog/sshole-long-password-auth-bypass.mdx)**. It stands
up an SSH server with the conditions the advisory describes and gives you a PoC
client plus a tool to measure what your libc's `crypt()` actually does.

> **For local, authorised, educational use only.** Everything here binds to
> `127.0.0.1`. Run the PoC only against this lab or a host you have written
> permission to test.

## What's honest about this lab

This image sets up the **conditions** for the bug — musl libc, OpenSSH without
PAM, password auth on, a locked `root` (`*`). It does **not** guarantee the
bypass fires: whether an oversized password actually logs `root` in depends on
the exact musl + OpenSSH versions on the base image, and patched builds reject
it. That's a feature of the lab, not a gap:

- `bob` is a **negative control** with a real password. The oversized string
  must never log him in. If it does, your harness is wrong, not the server.
- `check_crypt` measures the real `crypt()` behaviour on the target's libc, so
  you learn the truth for *that* build instead of trusting the advisory.

A rejected `root` login is the expected, safe result on a non-vulnerable build.
Confirm the CVE id and affected versions against your own distribution's
advisory before drawing conclusions — the numbers come from the public
advisory, not a vendor patch verified here.

## Files

| File | What it is |
| --- | --- |
| `Dockerfile` | Alpine + OpenSSH (no PAM), password auth, locked `root`, control user `bob`. |
| `sshole_poc.py` | Cleaned-up Paramiko client: one oversized-password login, captures stdout+stderr. |
| `check_crypt.c` | Prints what this libc's `crypt()` returns for an oversized password vs a `*`/`!` field. |

## Run it

```bash
cd labs/sshole

docker build --no-cache -t sshole-lab .
docker run -d --name sshole-lab -p 127.0.0.1:8222:22 sshole-lab

# Confirm the conditions: root locked ("*"), bob has a real $6$ hash.
docker exec -it sshole-lab grep -E '^(root|bob):' /etc/shadow
```

Client (in a virtualenv, so nothing touches your system Python):

```bash
python -m venv .venv
. .venv/bin/activate            # Windows: .venv\Scripts\activate
pip install paramiko

# The attempt against the locked account:
python sshole_poc.py --host 127.0.0.1 --port 8222 --user root --cmd id

# The negative control — must be rejected:
python sshole_poc.py --host 127.0.0.1 --port 8222 --user bob  --cmd id
```

Measure `crypt()` on the target's own libc:

```bash
docker exec -it sshole-lab check_crypt
```

Read `docker logs sshole-lab` to watch sshd's view of each attempt.

## Behind a corporate TLS proxy?

If `docker build` fails with `certificate verify failed` while `apk` fetches
packages, your network is running a TLS-inspecting proxy whose root CA the
container doesn't trust. Two fixes:

1. **Fetch over HTTP (already the default here).** The Dockerfile rewrites
   `/etc/apk/repositories` to `http://`. `apk` still verifies package
   signatures cryptographically, so this is safe for a throwaway lab, and it
   avoids the intercepted TLS entirely. Try the build again — it should work.

2. **Trust your org's root CA (needed if HTTP is also blocked, or you want
   HTTPS).** Export the proxy's root CA from your host's trust store and append
   it to the image's bundle *before* any `apk` call — appending directly avoids
   the chicken-and-egg of needing `apk` to install the certs:

   ```bash
   # On the host (Debian/Ubuntu), copy your org root CA into the build context:
   cp /usr/local/share/ca-certificates/<your-org-root-ca>.crt ./corp-root-ca.crt
   ```

   Then add this near the top of the Dockerfile, right after `FROM`:

   ```dockerfile
   COPY corp-root-ca.crt /tmp/corp-root-ca.crt
   RUN cat /tmp/corp-root-ca.crt >> /etc/ssl/cert.pem
   ```

   (You can drop the `sed ... http://` line once the CA is trusted.)

## Clean up

```bash
docker rm -f sshole-lab
```

## References

- CVE-2026-123158 — https://nvd.nist.gov/vuln/detail/CVE-2026-123158
- musl `crypt()` — https://git.musl-libc.org/cgit/musl/tree/src/crypt/crypt.c
- OpenSSH portable — https://github.com/openssh/openssh-portable
