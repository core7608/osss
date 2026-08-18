/* Aura OS — aura-assistant unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "../assistant.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

static char g_text[1024];
static void q(const char *in, const char *expect_text, const char *expect_action)
{
    AsstReply r;
    CHECK(asst_parse(in, "en", &r) == 0);
    snprintf(g_text, sizeof(g_text), "%s", r.text);
    CHECK(r.text[0] != '\0');
    if (expect_text)
        CHECK(strstr(r.text, expect_text) != NULL);
    if (expect_action)
        CHECK(strstr(r.action, expect_action) != NULL);
    else
        CHECK(r.action[0] == '\0');
}

int main(void)
{
    AsstReply r;

    printf("aura-assistant tests\n");

    /* greetings + identity */
    q("hello", NULL, NULL);
    CHECK(strstr(g_text, "Aura") != NULL);
    q("مرحبا", "أورا", NULL);
    q("who are you", "offline", NULL);
    q("help", "time", NULL);

    /* time / date */
    q("time", "time is", NULL);
    q("date", "Today is", NULL);

    /* calculator */
    q("2+2*2", "6", NULL);
    q("(10+5)*3-7", "38", NULL);

    /* app launch */
    q("open files", "Opening", "aura-files");
    q("open chrome", "Opening", "chrome.exe");
    q("open settings", NULL, "aura-settings");

    /* settings */
    q("set appearance dark", "dark", "appearance.mode Dark");
    q("set appearance light", "light", "appearance.mode Light");

    /* notes */
    q("note buy milk", "buy milk", "aura-widgets note buy milk");

    /* search */
    q("search report", "Searching", "aura-files");

    /* status */
    q("status", "Aura OS", NULL);

    /* fallback */
    q("xyzzy nonsense", "help", NULL);

    /* empty input */
    CHECK(asst_parse("", "en", &r) == -1);

    /* Arabic voice selection */
    asst_parse("time", "ar", &r);
    CHECK(!strcmp(r.voice, "ar"));
    asst_parse("time", "en", &r);
    CHECK(!strcmp(r.voice, "en"));

    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
