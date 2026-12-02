/*
 * check_crypt.c — shows the musl crypt() behaviour at the root of SSHole
 * (CVE-2026-123158). Run it INSIDE the target image, on musl libc.
 *
 * The vulnerable sshd path hashes your password attempt against a $5$/$6$ salt
 * BORROWED from a real account, then compares the result to the target
 * account's /etc/shadow field. musl's crypt() returns the error string "*" when
 * the key is over 256 bytes, and "*" is exactly what a key-only account has in
 * its shadow field — so the comparison matches and the login is accepted.
 *
 * This probe reproduces that crypt() call directly, so you can see the root
 * cause independently of whether sshd happens to be patched.
 *
 * Build: cc -O2 -o check_crypt check_crypt.c
 */
#include <stdio.h>
#include <string.h>

/* Forward-declared so this builds the same on musl and glibc without juggling
 * <crypt.h> vs <unistd.h>. */
extern char *crypt(const char *key, const char *salt);

int main(void)
{
    const char *salt   = "$6$abcdefghijklmnop";  /* a $6$ salt, as borrowed from a real account */
    const char *locked = "*";                    /* the target account's /etc/shadow field */

    char big[301];  memset(big, 'A', 300); big[300] = '\0';   /* 300 bytes: inside the 257-1024 window */
    char small[11]; memset(small, 'A', 10);  small[10] = '\0'; /* a normal length, for contrast */

    const char *rb = crypt(big,   salt);
    const char *rs = crypt(small, salt);

    printf("musl crypt() against a borrowed $6$ salt:\n\n");
    printf("  crypt(300*'A', \"%s\") = %s\n",  salt, rb ? rb : "(NULL)");
    printf("  crypt(10*'A',  \"%s\") = %s\n\n", salt, rs ? rs : "(NULL)");

    if (rb && strcmp(rb, locked) == 0) {
        printf("  => the 300-byte key hashes to \"*\", which EQUALS a key-only\n");
        printf("     account's \"%s\" shadow field. On an unpatched sshd that is the\n", locked);
        printf("     bypass: any 257-1024 byte password logs that account in.\n");
    } else {
        printf("  => the oversized key did not hash to \"*\" on this libc, so the\n");
        printf("     crypt-level precondition for the bypass is absent on this build.\n");
    }
    return 0;
}
