/*
 * check_crypt.c — does THIS system's crypt() make an oversized password
 * collide with a locked "*" shadow field?
 *
 * The SSHole advisory claims an overly long password makes crypt() fail and
 * return a value that equals the "*" in a locked account's shadow entry, so a
 * locked account accepts the password. Don't take that on faith — measure it
 * on the libc you actually run. Compile and run this on the SAME libc as the
 * target (e.g. INSIDE the Alpine container) and read what it prints.
 *
 * Build (musl / Alpine): cc -O2 -o check_crypt check_crypt.c
 * Build (glibc):         cc -O2 -o check_crypt check_crypt.c -lcrypt
 *
 * Interpreting the output:
 *   - prints "(NULL)"        -> crypt() returned NULL; a correct check rejects. Safe.
 *   - result != "*"          -> the locked field holds (musl may return "*0"/"*1"
 *                               precisely to avoid this collision). Safe.
 *   - result == "*"          -> COLLISION: a naive strcmp() check would accept a
 *                               locked account. This is the SSHole mechanism.
 */
#include <stdio.h>
#include <string.h>

/* Forward-declared so this compiles the same on musl (<unistd.h>) and
 * glibc (<crypt.h>) without juggling headers. */
extern char *crypt(const char *key, const char *salt);

static void probe(const char *label, const char *locked_field, int len)
{
    char pw[4096];
    if (len > (int)sizeof(pw) - 1)
        len = (int)sizeof(pw) - 1;
    memset(pw, 'A', (size_t)len);
    pw[len] = '\0';

    const char *r = crypt(pw, locked_field);
    printf("%-16s crypt(%d*'A', \"%s\") = %s\n",
           label, len, locked_field, r ? r : "(NULL)");

    if (r == NULL) {
        printf("                 => NULL: comparison rejects. Not vulnerable this way.\n");
    } else if (strcmp(r, locked_field) == 0) {
        printf("                 => COLLIDES with \"%s\": a locked account would accept it.\n",
               locked_field);
    } else {
        printf("                 => does not equal \"%s\": the locked field holds. Safe.\n",
               locked_field);
    }
}

int main(void)
{
    printf("Testing crypt() against locked shadow fields on this libc:\n\n");
    probe("oversized *",  "*",  300);
    probe("oversized !",  "!",  300);
    probe("normal-len *", "*",  12);   /* control: ordinary length vs locked field */
    printf("\nRun this inside the target's libc to know the truth for that build.\n");
    return 0;
}
