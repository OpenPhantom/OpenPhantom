/* update_rule.h: what the project's version file may say, and when a player is told about it.
 *
 * The file comes off the network and is kept in the game folder until the next start, so everything
 * in it is checked both times it is read. It can do exactly two things: name a number, and put one
 * line of plain text and one address in a message box. The address has to be a page of this project
 * on GitHub.
 */
#ifndef UPDATE_RULE_H
#define UPDATE_RULE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UPDATE_VERSION_MAX 16u
#define UPDATE_PAGE_MAX    160u
#define UPDATE_NEWS_MAX    201u

/* The only place a page may be. The slash at the end belongs to it: without it an account whose
 * name merely begins with ours would pass. */
#define UPDATE_PAGE_ROOT "https://github.com/OpenPhantom/"

#define UPDATE_CHECK_EVERY_S 86400u   /* one question a day, however often the game is started */

typedef struct update_release {
    char version[UPDATE_VERSION_MAX];   /* three numbers, "1.0.2" */
    char page[UPDATE_PAGE_MAX];
    char news[UPDATE_NEWS_MAX];         /* one line, may be empty */
} update_release_t;

/* Three numbers of up to three digits with dots between and nothing else. */
bool update_version_is_good(const char *version);

/* Under UPDATE_PAGE_ROOT, and only letters, digits and . _ - / after it. */
bool update_page_is_good(const char *page);

/* Printable ASCII. An empty line is good. */
bool update_news_is_good(const char *news);

/* Reads `version=`, `page=` and `news=` out of the file, one to a line; other lines are skipped.
 * False, with nothing written, unless the version and the page are there and all three are good. */
bool update_release_parse(const char *text, size_t size, update_release_t *out);

/* Whether `candidate` is a later version than `installed`. The installed one may carry a name after
 * its number, "1.0.1 Christmas Beta", which is not looked at. False when either cannot be read. */
bool update_version_is_newer(const char *candidate, const char *installed);

/* Whether the player is told: it is later than the build that runs, and it is not the version they
 * last said no to. `declined` may be empty. */
bool update_should_tell(const update_release_t *release, const char *installed,
                        const char *declined);

/* Whether a day has gone by since `last`, 0 for never. A clock that was set back asks again. */
bool update_check_is_due(uint32_t now, uint32_t last);

#endif /* UPDATE_RULE_H */
