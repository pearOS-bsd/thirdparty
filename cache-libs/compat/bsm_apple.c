/*
 * The names Apple's libbsm exports that the published OpenBSM-21 does not have, written
 * from the behaviour of the macOS 26.7.2 library (disassembly of each function).
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * au_close_with_errors() needs the record table of bsm_audit.c, au_print_flags_tok() the
 * printers of bsm_io.c: build.sh compiles those two sources through this file
 * (PEAR_WITH_AUDIT, PEAR_WITH_IO) instead of on their own.
 */
#include <config/config.h>

#include <sys/types.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <grp.h>
#include <pwd.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>

#ifdef PEAR_WITH_IO
/* NORESOLVE: user and group names are not looked up, the printers then write the numbers */
static __thread int pear_noresolve;

static struct passwd *
pear_getpwuid(uid_t u)
{
	return pear_noresolve ? NULL : getpwuid(u);
}

static struct group *
pear_getgrgid(gid_t g)
{
	return pear_noresolve ? NULL : getgrgid(g);
}

#define getpwuid(u)	pear_getpwuid(u)
#define getgrgid(g)	pear_getgrgid(g)
#include "bsm_io.c"

void au_print_flags_tok(FILE *, tokenstr_t *, char *, int);

void
au_print_flags_tok(FILE *outfp, tokenstr_t *tok, char *del, int oflags)
{
	char raw = (oflags & 0x1) != 0, sfrm = (oflags & 0x2) != 0;

	pear_noresolve = (oflags & 0x8) != 0;
	if (oflags & 0x4)
		au_print_tok_xml(outfp, tok, del, raw, sfrm);
	else
		au_print_tok(outfp, tok, del, raw, sfrm);
	pear_noresolve = 0;
}
#endif /* PEAR_WITH_IO */

#ifdef PEAR_WITH_AUDIT
#include "bsm_audit.c"

int au_close_with_errors(int, int, short);

int
au_close_with_errors(int d, int keep, short event)
{
	au_record_t *rec = open_desc_table[d];
	int error, ret = 0;

	if (rec == NULL || rec->used == 0) {
		errno = EINVAL;
		return (-10);
	}
	if (keep) {
		if (rec->len >= 0x7f20) {
			fprintf(stderr, "au_close failed");
			errno = ENOMEM;
			ret = -20;
		} else if ((error = au_assemble(rec, event)) < 0) {
			ret = -30 - error;
		} else if (audit(rec->data, rec->len) != 0) {
			ret = -40 - errno;
		}
	}
	au_teardown(rec);
	return (ret);
}
#endif /* PEAR_WITH_AUDIT */

#if !defined(PEAR_WITH_IO) && !defined(PEAR_WITH_AUDIT)
#include <sys/event.h>
#include <bsm/libbsm.h>
#include <bsm/audit_internal.h>
#include <mach/message.h>

#define PEAR_AUT_KRB5		0xee
#define PEAR_AUT_CERT_HASH	0xef
#define PEAR_AUT_IDENTITY	0xed

typedef struct au_sdev_handle {
	FILE	*fp;
	u_char	*buf;
	int	 len;
	int	 off;
} au_sdev_handle_t;

typedef struct pear_aia {
	uint32_t	ai_auid;
	uint32_t	am_success, am_failure;
	uint32_t	at_port, at_type, at_addr[4];
	uint32_t	ai_asid;
	uint64_t	ai_flags;
} pear_aia_t;

au_sdev_handle_t *au_sdev_open(int);
int au_sdev_close(au_sdev_handle_t *);
int au_sdev_fd(au_sdev_handle_t *);
int au_sdev_read_aia(au_sdev_handle_t *, int *, pear_aia_t *);
ssize_t au_sflagstostr(uint64_t, size_t, char *);
int au_strtosflags(const char *, uint64_t *);
token_t *au_to_certificate_hash(const char **);
token_t *au_to_krb5_principal(const char **);
token_t *au_to_identity(uint32_t, const char *, u_char, const char *, u_char, const uint8_t *, uint16_t);
int audit_get_ctlmode(void *, size_t);
int audit_get_expire_after(void *, size_t);
int audit_get_sflags(uint64_t *);
int audit_set_sflags(uint64_t);
int audit_get_sflags_mask(const char *, void *);
int audit_set_sflags_mask(const char *, void *);
int getacsflagsmask(const char *, void *);
int audit_set_terminal_id_ex(au_tid_addr_t *);
int audit_set_terminal_port(dev_t *);
int audit_set_terminal_host(uint32_t *);
int audit_write(short, token_t *, token_t *, char, int);
int audit_write_success_ex(short, token_t *, au_id_t, uid_t, gid_t, uid_t, gid_t, pid_t, au_asid_t, au_tid_addr_t *);
int audit_write_failure_ex(short, char *, int, au_id_t, uid_t, gid_t, uid_t, gid_t, pid_t, au_asid_t, au_tid_addr_t *);
int audit_write_failure_na_ex(short, char *, int, uid_t, gid_t, pid_t, au_tid_addr_t *);

/* Audit session device. */

au_sdev_handle_t *
au_sdev_open(int flags)
{
	au_sdev_handle_t *h;
	int on;

	if ((h = malloc(sizeof(*h))) == NULL)
		return (NULL);
	if ((h->fp = fopen("/dev/auditsessions", "r")) == NULL)
		goto fail;
	h->buf = NULL;
	h->len = h->off = 0;
	if (flags & 0x10000) {			/* AUSDEVF_ALLSESSIONS */
		on = 1;
		if (ioctl(fileno(h->fp), 0x80045365UL, &on) < 0)
			goto fail_open;
	}
	if (flags & 0x1) {			/* AUSDEVF_NONBLOCK */
		on = 1;
		if (ioctl(fileno(h->fp), FIONBIO, &on) < 0)
			goto fail_open;
	}
	return (h);
fail_open:
	fclose(h->fp);
fail:
	free(h);
	return (NULL);
}

int
au_sdev_close(au_sdev_handle_t *h)
{
	int r = fclose(h->fp);

	if (h->buf != NULL)
		free(h->buf);
	free(h);
	return (r);
}

int
au_sdev_fd(au_sdev_handle_t *h)
{
	return (fileno(h->fp));
}

/* Read the next record of the device into h->buf.  0, or -1 with h->len -1. */
static int
sdev_fill(au_sdev_handle_t *h)
{
	uint32_t len;
	int c;

	do {
		c = fgetc(h->fp);
		if (ferror(h->fp))
			goto cleared;
		c &= 0xff;
	} while (c != 0x14 && c != 0x15 && c != 0x79 && c != 0x74);	/* a header token */

	if (fread(&len, 1, 4, h->fp) < 4) {
		if (ferror(h->fp))
			goto cleared;
		errno = EINVAL;
		goto out;
	}
	len = __builtin_bswap32(len);
	if (len <= 4) {
		errno = EINVAL;
		goto out;
	}
	if ((h->buf = calloc(1, len)) == NULL)
		goto out;
	h->buf[0] = c;
	h->buf[1] = len >> 24;
	h->buf[2] = len >> 16;
	h->buf[3] = len >> 8;
	h->buf[4] = len;
	if (fread(h->buf + 5, 1, len - 5, h->fp) < len - 5) {
		free(h->buf);
		h->buf = NULL;
		if (ferror(h->fp))
			goto cleared;
		goto out;
	}
	h->len = (int)len;
	if (h->len < 0)
		goto out;
	h->off = 0;
	return (0);
cleared:
	clearerr(h->fp);
out:
	h->len = -1;
	return (-1);
}

/* One token of a session record.  0 at the trailer, -2 when the record ends without one. */
int
au_sdev_read_aia(au_sdev_handle_t *h, int *event, pear_aia_t *aia)
{
	tokenstr_t tok;

	*event = 0;
	memset(aia, 0, sizeof(*aia));
	if (h->buf == NULL && sdev_fill(h) != 0)
		return (-1);
	while (h->off < h->len) {
		if (au_fetch_tok(&tok, h->buf + h->off, h->len - h->off) != 0)
			return (-1);
		switch (tok.id) {
		case AUT_HEADER32:
			*event = tok.tt.hdr32.e_type;
			break;
		case AUT_SUBJECT32:
			aia->ai_auid = tok.tt.subj32.auid;
			aia->ai_asid = tok.tt.subj32.sid;
			aia->at_port = tok.tt.subj32.tid.port;
			aia->at_type = AU_IPv4;
			aia->at_addr[0] = tok.tt.subj32.tid.addr;
			break;
		case AUT_SUBJECT32_EX:
			aia->ai_auid = tok.tt.subj32_ex.auid;
			aia->ai_asid = tok.tt.subj32_ex.sid;
			aia->at_port = tok.tt.subj32_ex.tid.port;
			aia->at_type = tok.tt.subj32_ex.tid.type;
			memcpy(aia->at_addr, tok.tt.subj32_ex.tid.addr, sizeof(aia->at_addr));
			break;
		case AUT_ARG32:
			if (tok.tt.arg32.no == 3 && strncmp(tok.tt.arg32.text, "am_success", 10) == 0)
				aia->am_success = tok.tt.arg32.val;
			else if (tok.tt.arg32.no == 2 && strncmp(tok.tt.arg32.text, "am_failure", 10) == 0)
				aia->am_failure = tok.tt.arg32.val;
			break;
		case AUT_ARG64:
			if (tok.tt.arg64.no == 1 && strncmp(tok.tt.arg64.text, "sflags", 6) == 0)
				aia->ai_flags = tok.tt.arg64.val;
			break;
		case AUT_TRAILER:
			h->off += tok.len;
			if (h->off == h->len) {
				free(h->buf);
				h->buf = NULL;
				h->len = h->off = 0;
			}
			return (0);
		}
		h->off += tok.len;
	}
	return (-2);
}

/* Session flags. */

static const struct {
	uint64_t	 flag;
	const char	*name;
} sflags[] = {
	{ 0x0001, "is_initial" },
	{ 0x0010, "has_graphic_access" },
	{ 0x0020, "has_tty" },
	{ 0x1000, "is_remote" },
	{ 0x2000, "has_console_access" },
	{ 0x4000, "has_authenticated" },
};
#define NSFLAGS	(sizeof(sflags) / sizeof(sflags[0]))

ssize_t
au_sflagstostr(uint64_t flags, size_t size, char *buf)
{
	int first = 1;
	size_t i;

	if (size == 0)
		return (-1);
	buf[0] = '\0';
	for (i = 0; i < NSFLAGS; i++) {
		if ((flags & sflags[i].flag) == 0)
			continue;
		if (!first && strlcat(buf, ",", size) >= size)
			return (-1);
		if (strlcat(buf, sflags[i].name, size) >= size)
			return (-1);
		first = 0;
	}
	return ((ssize_t)strlen(buf));
}

int
au_strtosflags(const char *str, uint64_t *flags)
{
	char *copy, *next, *word;
	size_t i;

	*flags = 0;
	if ((copy = strdup(str)) == NULL)
		return (-1);
	next = copy;
	while ((word = strsep(&next, ",")) != NULL) {
		for (i = 0; i < NSFLAGS && strcmp(word, sflags[i].name) != 0; i++)
			;
		if (i == NSFLAGS) {
			free(copy);
			errno = EINVAL;
			return (-1);
		}
		*flags |= sflags[i].flag;
	}
	free(copy);
	return (0);
}

/* Tokens. */

static token_t *
new_token(size_t len)
{
	token_t *t = malloc(sizeof(*t));

	if (t == NULL)
		return (NULL);
	t->len = len;
	if ((t->t_data = calloc(1, len)) == NULL) {
		free(t);
		return (NULL);
	}
	return (t);
}

static u_char *
put32(u_char *p, uint32_t v)
{
	*p++ = v >> 24;
	*p++ = v >> 16;
	*p++ = v >> 8;
	*p++ = v;
	return (p);
}

static u_char *
put16(u_char *p, uint16_t v)
{
	*p++ = v >> 8;
	*p++ = v;
	return (p);
}

/* id, the number of strings, the strings with their NULs */
static token_t *
to_strings(const char **strs, u_char id)
{
	uint32_t n, i;
	size_t len = 5;
	token_t *t;
	u_char *p;

	for (n = 0; strs[n] != NULL; n++)
		len += (int)strlen(strs[n]) + 1;
	if ((t = new_token(len)) == NULL)
		return (NULL);
	p = t->t_data;
	*p++ = id;
	p = put32(p, n);
	for (i = 0; i < n; i++) {
		memcpy(p, strs[i], strlen(strs[i]) + 1);
		p += strlen(strs[i]) + 1;
	}
	return (t);
}

token_t *
au_to_certificate_hash(const char **hashes)
{
	return (to_strings(hashes, PEAR_AUT_CERT_HASH));
}

token_t *
au_to_krb5_principal(const char **principal)
{
	return (to_strings(principal, PEAR_AUT_KRB5));
}

token_t *
au_to_kevent(struct kevent *ev)
{
	(void)ev;
	return (NULL);	/* as on the Mac: no token */
}

token_t *
au_to_identity(uint32_t signer_type, const char *signing_id, u_char signing_id_truncated,
    const char *team_id, u_char team_id_truncated, const uint8_t *cdhash, uint16_t cdhash_len)
{
	size_t sl = signing_id != NULL ? strlen(signing_id) : 0;
	size_t tl = team_id != NULL ? strlen(team_id) : 0;
	token_t *t = new_token(sl + tl + cdhash_len + 15);
	u_char *p;

	if (t == NULL)
		return (NULL);
	p = t->t_data;
	*p++ = PEAR_AUT_IDENTITY;
	p = put32(p, signer_type);
	p = put16(p, sl + 1);
	if (sl != 0)
		memcpy(p, signing_id, sl);
	p += sl + 1;
	*p++ = signing_id_truncated;
	p = put16(p, tl + 1);
	if (tl != 0)
		memcpy(p, team_id, tl);
	p += tl + 1;
	*p++ = team_id_truncated;
	p = put16(p, cdhash_len);
	if (cdhash_len != 0)
		memcpy(p, cdhash, cdhash_len);
	return (t);
}

/* Kernel audit control. */

int
audit_get_ctlmode(void *mode, size_t size)
{
	if (size != 1) {
		errno = EINVAL;
		return (-1);
	}
	return (auditon(41, mode, 1));
}

int
audit_get_expire_after(void *expire, size_t size)
{
	if (size != 24) {
		errno = EINVAL;
		return (-1);
	}
	return (auditon(43, expire, 24));
}

int
audit_get_sflags(uint64_t *flags)
{
	return (auditon(39, flags, 8));
}

int
audit_set_sflags(uint64_t flags)
{
	return (auditon(40, &flags, 8));
}

int
audit_get_sflags_mask(const char *name, void *mask)
{
	(void)name;
	(void)mask;
	errno = ENOSYS;
	return (-1);
}

int
audit_set_sflags_mask(const char *name, void *mask)
{
	(void)name;
	(void)mask;
	errno = ENOSYS;
	return (-1);
}

int
getacsflagsmask(const char *name, void *mask)
{
	(void)name;
	(void)mask;
	errno = ENOSYS;
	return (-1);
}

int
audit_set_terminal_id_ex(au_tid_addr_t *tid)
{
	int r;

	if (tid == NULL)
		return (-66049);	/* kAUBadParamErr */
	if ((r = audit_set_terminal_port((dev_t *)&tid->at_port)) != 0)
		return (r);
	return (audit_set_terminal_host(tid->at_addr));
}

int
audit_write_success_ex(short event, token_t *tok, au_id_t auid, uid_t euid, gid_t egid,
    uid_t ruid, gid_t rgid, pid_t pid, au_asid_t sid, au_tid_addr_t *tid)
{
	token_t *subject = au_to_subject32_ex(auid, euid, egid, ruid, rgid, pid, sid, tid);

	if (subject == NULL) {
		syslog(LOG_ERR, "%s: au_to_subject32_ex() failed", "audit_write_success_ex()");
		return (-66045);
	}
	return (audit_write(event, subject, tok, 0, 0));
}

int
audit_write_failure_ex(short event, char *errmsg, int errret, au_id_t auid, uid_t euid,
    gid_t egid, uid_t ruid, gid_t rgid, pid_t pid, au_asid_t sid, au_tid_addr_t *tid)
{
	token_t *subject, *errtok;

	subject = au_to_subject32_ex(auid, euid, egid, ruid, rgid, pid, sid, tid);
	if (subject == NULL) {
		syslog(LOG_ERR, "%s: au_to_subject32_ex() failed", "audit_write_failure_ex()");
		return (-66045);
	}
	if ((errtok = au_to_text(errmsg)) == NULL) {
		au_free_token(subject);
		syslog(LOG_ERR, "%s: au_to_text() failed", "audit_write_failure_ex()");
		return (-66039);
	}
	return (audit_write(event, subject, errtok, -1, errret));
}

int
audit_write_failure_na_ex(short event, char *errmsg, int errret, uid_t euid, gid_t egid,
    pid_t pid, au_tid_addr_t *tid)
{
	return (audit_write_failure_ex(event, errmsg, errret, -1, euid, egid, -1, -1, pid, -1, tid));
}

/* The fields of a Mach audit token. */
#define TOKEN_FIELD(name, type, index)					\
	type name(audit_token_t);					\
	type name(audit_token_t token) { return ((type)token.val[index]); }

TOKEN_FIELD(audit_token_to_auid, uid_t, 0)
TOKEN_FIELD(audit_token_to_euid, uid_t, 1)
TOKEN_FIELD(audit_token_to_egid, gid_t, 2)
TOKEN_FIELD(audit_token_to_ruid, uid_t, 3)
TOKEN_FIELD(audit_token_to_rgid, gid_t, 4)
TOKEN_FIELD(audit_token_to_pid, pid_t, 5)
TOKEN_FIELD(audit_token_to_asid, au_asid_t, 6)
TOKEN_FIELD(audit_token_to_pidversion, int, 7)
#endif
