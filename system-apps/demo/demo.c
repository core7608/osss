/* Aura OS — system-apps demo composite: every essential app in one frame.
 * GPL-3.0-or-later. Renders the full suite into a single canvas and saves
 * it as PPM (converted to PNG for the docs by the Makefile demo target).
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui.h"
#include "tokens.h"

#include "../files/files.h"
#include "../settings/settings.h"
#include "../activity/activity.h"
#include "../appcenter/appcenter.h"
#include "../update/update.h"
#include "../about/about.h"
#include "../firewall/firewall.h"
#include "../vault/vault.h"
#include "../crash/crash.h"
#include "../widgets/widgets.h"
#include "../guard/guard.h"

extern void files_render(AuraCanvas *, int, int, int, int, FsEntry **, int, int);
extern void settings_render(AuraCanvas *, int, int, int, int, SSection **, int);
extern void activity_render(AuraCanvas *, int, int, int, int, ActGroup **, int, int);
extern void appcenter_render(AuraCanvas *, int, int, int, int, AppEntry **, int, const char *, int);
extern void update_render(AuraCanvas *, int, int, int, int, UpdStage, const char *, int);
extern void about_render(AuraCanvas *, int, int, int, int, int, Fact *);
extern void firewall_render(AuraCanvas *, int, int, int, int, FwRule *, int, int);
extern void vault_render(AuraCanvas *, int, int, int, int, VSnap *, int, const int *, int);
extern void crash_render(AuraCanvas *, int, int, int, int, CrashRec **, int, int);
extern void widgets_render(AuraCanvas *, int, int, int, int, int, int, int, char **, int);
extern void guard_render(AuraCanvas *, int, int, int, int, const char *, const char *);

int main(int argc, char **argv)
{
    const char *out = argc >= 2 ? argv[1] : "demo.ppm";
    AuraCanvas *c = ui_canvas(1600, 1200,
                              (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
    SSection **secs;
    int nsecs;
    Fact *facts;
    int i;

    FwRule fw[] = {
        { "", 1, 0 },
        { "App Bridge", 1, 0 },
        { "App Bridge", 0, 1 },
    };
    VSnap vsnaps[4] = {
        { 1700000000LL, (char *)"aura-1700000000" },
        { 1699996400LL, (char *)"aura-1699996400" },
        { 1699992800LL, (char *)"aura-1699992800" },
        { 1699989200LL, (char *)"aura-1699989200" },
    };
    int vkeep[4] = { 1, 1, 1, 0 };
    VSnap *varr = vsnaps;
    char *notes[] = { (char *)"buy milk", (char *)"call plumber", NULL };
    char *fake_names[] = { (char *)"Notepad++", (char *)"7-Zip",
                           (char *)"VLC", (char *)"Firefox", NULL };
    AppEntry *fake_apps[5];

    if (!c)
        return 1;

    /* row 0: Files, Settings, Activity */
    {
        FsEntry e0 = { .name = (char *)"presentation.pdf", .kind = (char *)"Document", .size = 120000, .is_dir = 0 };
        FsEntry e1 = { .name = (char *)"photos", .kind = (char *)"Folder", .size = 0, .is_dir = 1 };
        FsEntry e2 = { .name = (char *)"setup.exe", .kind = (char *)"Windows application", .size = 4200000, .is_dir = 0 };
        FsEntry e3 = { .name = (char *)"budget.xlsx", .kind = (char *)"Document", .size = 64000, .is_dir = 0 };
        FsEntry *fa[5] = { &e0, &e1, &e2, &e3, NULL };
        files_render(c, 20, 20, 500, 360, fa, 4, 1);
    }
    secs = settings_registry(&nsecs);
    settings_render(c, 536, 20, 500, 360, secs, 0);
    {
        ActGroup a0 = { .friendly = (char *)"Aura Shell", .rss_kb = 420000, .cpu_ticks = 900 };
        ActGroup a1 = { .friendly = (char *)"App Bridge", .rss_kb = 280000, .cpu_ticks = 300 };
        ActGroup a2 = { .friendly = (char *)"Audio Service", .rss_kb = 90000, .cpu_ticks = 80 };
        ActGroup a3 = { .friendly = (char *)"Background process", .rss_kb = 12000, .cpu_ticks = 10 };
        ActGroup *aa[5] = { &a0, &a1, &a2, &a3, NULL };
        activity_render(c, 1052, 20, 500, 360, aa, 4, 0);
    }

    /* row 1: App Center, Software Update, About */
    for (i = 0; i < 4; i++) {
        AppEntry *a = calloc(1, sizeof(*a));
        a->id = strdup(fake_names[i]);
        a->name = strdup(fake_names[i]);
        a->summary = strdup("Open-source Windows application");
        a->category = strdup("Apps");
        a->license = strdup("open source");
        a->website = strdup("https://example.com");
        a->url = strdup("https://example.com/x.exe");
        a->type = strdup("exe");
        fake_apps[i] = a;
    }
    fake_apps[4] = NULL;
    appcenter_render(c, 20, 396, 500, 360, fake_apps, 4,
                     "/usr/lib/aura/.compat", 0);
    update_render(c, 536, 396, 500, 360, U_AVAILABLE, "1.1", 0);
    facts = NULL;
    about_facts(&facts);
    about_render(c, 1052, 396, 500, 360, 0, facts);
    about_facts_free(facts);

    /* row 2: Firewall, Aura Vault, Crash Reports */
    firewall_render(c, 20, 772, 500, 360, fw, 3, 0);
    vault_render(c, 536, 772, 500, 360, varr, 4, vkeep, 0);
    {
        CrashRec cr = { .name = (char *)"App Bridge",
                        .message = (char *)"The application quit unexpectedly.",
                        .file = (char *)"app.exe",
                        .timestamp = 1700000000LL, .signal = 0,
                        .exit_status = 5 };
        CrashRec *cra[2] = { &cr, NULL };
        crash_render(c, 1052, 772, 500, 360, cra, 1, 0);
    }

    /* row 3: Widgets, App Guard */
    widgets_render(c, 20, 1148, 500, 330, 2026, 8, 19, notes, 2);
    guard_render(c, 536, 1148, 500, 330, "photo.exe",
                 "https://example.com/dl");

    ui_save_ppm(c, out);
    printf("demo written to %s\n", out);
    ui_canvas_free(c);
    return 0;
}
