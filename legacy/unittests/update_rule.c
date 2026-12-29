/* update_rule.c: what the version file from the network may say, and when a player is told. */
#include "unittest.h"

#include "common/text.h"
#include "update_rule.h"

#include <stdint.h>
#include <string.h>

#define PAGE "https://github.com/OpenPhantom/OpenPhantom/releases"

static bool parses(const char *text, update_release_t *out)
{
    return update_release_parse(text, strlen(text), out);
}

static void the_file(void)
{
    update_release_t r;
    char             long_news[400];

    ut_section("the file");
    memset(&r, 0, sizeof r);
    ut_check(parses("version=1.0.3\npage=" PAGE "\nnews=Two fixes.\n", &r) &&
             strcmp(r.version, "1.0.3") == 0 && strcmp(r.page, PAGE) == 0 &&
             strcmp(r.news, "Two fixes.") == 0, "all three lines are read");
    ut_check(parses("version=1.0.3\r\npage=" PAGE "\r\n", &r) && r.news[0] == '\0',
             "Windows line ends are taken off, and the news may be missing");
    ut_check(parses("# a remark\nlater=1\npage=" PAGE "\nversion=1.0.3", &r),
             "unknown lines are skipped, and the last line needs no end");
    ut_check(!parses("version=1.0.3\n", &r), "no page, no release");
    ut_check(!parses("page=" PAGE "\n", &r), "no version, no release");
    ut_check(!parses("", &r) && !update_release_parse(NULL, 0, &r), "nothing is not a release");
    ut_check(!parses("<html>404</html>", &r), "a web page is not a release");
    ut_check(!update_release_parse("version=1.0\0.3\npage=" PAGE "\n", 80, &r) ,
             "a NUL inside a value is refused");

    text_format(long_news, sizeof long_news, "%s", "version=1.0.3\npage=" PAGE "\nnews=");
    memset(long_news + strlen(long_news), 'a', UPDATE_NEWS_MAX);
    long_news[strlen("version=1.0.3\npage=" PAGE "\nnews=") + UPDATE_NEWS_MAX] = '\0';
    ut_check(!parses(long_news, &r), "news one character too long refuses the file");
    long_news[strlen(long_news) - 1u] = '\0';
    ut_check(parses(long_news, &r) && strlen(r.news) == UPDATE_NEWS_MAX - 1u,
             "news of exactly the length it may have is read");
}

static void the_page(void)
{
    ut_section("the page it may open");
    ut_check(update_page_is_good(PAGE), "the releases page");
    ut_check(update_page_is_good(PAGE "/tag/i2.0.2"), "one release");
    ut_check(!update_page_is_good("http://github.com/OpenPhantom/OpenPhantom"), "never plain http");
    ut_check(!update_page_is_good("https://github.com/OpenPhantomX/x"),
             "an account whose name begins with ours is somebody else");
    ut_check(!update_page_is_good("https://github.com.example.org/OpenPhantom/"),
             "a host whose name begins with GitHub's is somebody else");
    ut_check(!update_page_is_good("https://github.com/OpenPhantom/../other"),
             "no steps up out of the project");
    ut_check(!update_page_is_good("https://github.com/OpenPhantom/x?y=1"), "no question mark");
    ut_check(!update_page_is_good("https://github.com/OpenPhantom/%2e%2e/x"), "no escapes");
    ut_check(!update_page_is_good("https://github.com/OpenPhantom/a b"), "no spaces");
    ut_check(!update_page_is_good("https://github.com/OpenPhantom/x\" /k calc"), "no quotes");
    ut_check(!update_page_is_good("C:\\Windows\\System32\\calc.exe"), "no program");
    ut_check(!update_page_is_good("") && !update_page_is_good(NULL), "nothing is not a page");
}

static void the_news(void)
{
    ut_section("the news");
    ut_check(update_news_is_good("") && update_news_is_good("100% done, really."), "plain text");
    ut_check(!update_news_is_good("one\ttwo") && !update_news_is_good("one\ntwo"),
             "no control characters");
    ut_check(!update_news_is_good("caf\xC3\xA9"), "nothing outside ASCII, the box is not Unicode");
}

static void the_versions(void)
{
    ut_section("which version is later");
    ut_check(update_version_is_newer("1.0.3", "1.0.2"), "the next patch");
    ut_check(!update_version_is_newer("1.0.2", "1.0.2"), "the same one is not newer");
    ut_check(!update_version_is_newer("1.0.1", "1.0.2"), "an older one is not newer");
    ut_check(update_version_is_newer("1.0.10", "1.0.9"), "ten comes after nine");
    ut_check(update_version_is_newer("2.0.0", "1.9.9"), "the first number decides");
    ut_check(!update_version_is_newer("1.9.9", "2.0.0"), "in both directions");
    ut_check(!update_version_is_newer("1.0.1", "1.0.1 Christmas Beta"),
             "a name behind the number is not looked at");
    ut_check(update_version_is_newer("1.0.2", "1.0.1 Christmas Beta"),
             "and does not hide a later one");
    ut_check(!update_version_is_newer("1.0.2b", "1.0.1") &&
             !update_version_is_newer("1.0", "0.9.9") &&
             !update_version_is_newer("1.0.2.1", "1.0.1") &&
             !update_version_is_newer("-1.0.2", "1.0.1") &&
             !update_version_is_newer("1.0.1000", "1.0.1") &&
             !update_version_is_newer("", "1.0.1"), "anything but three short numbers is refused");
    ut_check(!update_version_is_newer("1.0.2", "") && !update_version_is_newer("1.0.2", NULL),
             "an unknown build is never told");
}

static void who_is_told(void)
{
    update_release_t r;

    ut_section("who is told");
    (void)parses("version=1.0.3\npage=" PAGE "\n", &r);
    ut_check(update_should_tell(&r, "1.0.2", ""), "somebody with an older build");
    ut_check(!update_should_tell(&r, "1.0.3", ""), "nobody with this one");
    ut_check(!update_should_tell(&r, "1.0.2", "1.0.3"), "nobody who said no to this one");
    ut_check(update_should_tell(&r, "1.0.1", "1.0.2"), "somebody who said no to the one before");
    memset(&r, 0, sizeof r);
    ut_check(!update_should_tell(&r, "1.0.2", ""), "nobody when nothing was ever read");
    (void)parses("version=1.0.3\npage=" PAGE "\n", &r);
    text_format(r.page, sizeof r.page, "%s", "https://example.org/");
    ut_check(!update_should_tell(&r, "1.0.2", ""),
             "nobody when the kept file was changed to another page");
}

static void once_a_day(void)
{
    ut_section("once a day");
    ut_check(update_check_is_due(1000u, 0u), "the first time");
    ut_check(!update_check_is_due(100000u, 99999u), "not a second later");
    ut_check(!update_check_is_due(100000u + UPDATE_CHECK_EVERY_S - 1u, 100000u),
             "not a second before the day is over");
    ut_check(update_check_is_due(100000u + UPDATE_CHECK_EVERY_S, 100000u), "after a day");
    ut_check(update_check_is_due(5000u, 100000u), "when the clock was set back");
}

int main(void)
{
    the_file();
    the_page();
    the_news();
    the_versions();
    who_is_told();
    once_a_day();
    return ut_summary("update rule");
}
