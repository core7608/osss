/* Aura OS — aura-firewall unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../firewall.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    FwRule rules[] = {
        { "", 1, 0 },
        { "App Bridge", 1, 0 },
        { "App Bridge", 0, 1 },
    };
    char *script;
    char summary[512];

    printf("aura-firewall tests\n");

    script = fw_generate_nft(rules, 3, 0, 1);
    CHECK(script != NULL);
    CHECK(strstr(script, "table inet aura") != NULL);
    CHECK(strstr(script, "policy drop") != NULL);   /* inbound default */
    CHECK(strstr(script, "policy accept") != NULL); /* outbound default */
    CHECK(strstr(script, "established,related") != NULL);
    CHECK(strstr(script, "iif lo accept") != NULL);
    free(script);

    /* deny-everything variant */
    script = fw_generate_nft(rules, 3, 0, 0);
    CHECK(script && strstr(script, "policy drop"));
    free(script);

    fw_summary(rules, 3, summary, sizeof(summary));
    CHECK(strstr(summary, "3 rule(s)") != NULL);
    CHECK(strstr(summary, "App Bridge deny in") != NULL);

    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
