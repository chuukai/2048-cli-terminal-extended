#ifndef GETTEXT_H
#define GETTEXT_H

/*
 * Optional gettext support
 * If libintl.h is not available (e.g., on macOS), provide stub macros/functions
 */

#ifdef HAVE_LIBINTL
#include <libintl.h>
#else
/* Stubs when gettext is not available */
#define gettext(Msgid) ((const char *) (Msgid))
#define dgettext(Domainname, Msgid) ((const char *) (Msgid))
#define dcgettext(Domainname, Msgid, Category) ((const char *) (Msgid))
#define ngettext(Msgid1, Msgid2, N) \
    ((N) == 1 ? (const char *) (Msgid1) : (const char *) (Msgid2))
#define dngettext(Domainname, Msgid1, Msgid2, N) \
    ((N) == 1 ? (const char *) (Msgid1) : (const char *) (Msgid2))
#define dcngettext(Domainname, Msgid1, Msgid2, N, Category) \
    ((N) == 1 ? (const char *) (Msgid1) : (const char *) (Msgid2))

static inline const char *textdomain(const char *domainname)
{
    return domainname;
}

static inline const char *bindtextdomain(const char *domainname, const char *dirname)
{
    (void) domainname;
    return dirname;
}

static inline const char *bind_textdomain_codeset(const char *domainname, const char *codeset)
{
    (void) domainname;
    return codeset;
}
#endif /* HAVE_LIBINTL */

/* Include locale.h for setlocale if available */
#ifdef HAVE_LOCALE_H
#include <locale.h>
#else
#include <stddef.h>
#define LC_ALL 0
#define LC_CTYPE 1

static inline char *setlocale(int category, const char *locale)
{
    (void) category;
    (void) locale;
    return NULL;
}
#endif /* HAVE_LOCALE_H */

#endif /* GETTEXT_H */
