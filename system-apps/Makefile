# Aura OS — system apps: one visual language, shared toolkit.
#
# Every app links the compositor's rasterizer + tokens through aura-ui,
# so the whole suite renders identically and never hardcodes colors.
# Pure logic lives in each app's core file (unit tested); the UI render
# functions drive the compositor screenshots and CI pixel checks.
#
# Note: per-app rules are generated with $(eval) because GNU make does
# not match pattern rules whose prerequisite patterns contain two '%'.

CC      ?= cc
CFLAGS  ?= -O2 -g
CWARN    = -Wall -Wextra
CPPFLAGS = -Iaura-ui -I../compositor/shell \
           -I../compositor/theming

OBJ = bin/obj
OBJS = $(OBJ)/draw.o $(OBJ)/effects.o $(OBJ)/ui.o $(OBJ)/l10n.o

APPS = calc files settings activity appcenter update about firewall \
       vault crash devconsole widgets guard assistant

.PHONY: all test check clean demo

all: $(APPS:%=bin/aura-%)

bin $(OBJ):
	mkdir -p $@

$(OBJ)/draw.o: ../compositor/shell/draw.c | $(OBJ)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CWARN) -c $< -o $@

$(OBJ)/effects.o: ../compositor/shell/effects.c | $(OBJ)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CWARN) -c $< -o $@

$(OBJ)/ui.o: aura-ui/ui.c | $(OBJ)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CWARN) -c $< -o $@

$(OBJ)/l10n.o: aura-ui/l10n.c | $(OBJ)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CWARN) -c $< -o $@

# --- app binaries (main + core + shared objects) ------------------------
define APP_RULE
bin/aura-$(1): $(1)/main.c $(1)/$(1).c $$(OBJS) | bin
	$$(CC) $$(CPPFLAGS) $$(CFLAGS) $$(CWARN) $$^ -o $$@ -lm
endef

# devconsole additionally links the calculator evaluator
define DEVCON_RULE
bin/aura-devconsole: devconsole/main.c devconsole/devconsole.c calc/calc.c $$(OBJS) | bin
	$$(CC) $$(CPPFLAGS) $$(CFLAGS) $$(CWARN) $$^ -o $$@ -lm
endef

# --- per-app unit tests --------------------------------------------------
define TEST_RULE
bin/test-$(1): $(1)/tests/test_$(1).c $(1)/$(1).c $$(OBJS) | bin
	$$(CC) $$(CPPFLAGS) $$(CFLAGS) $$(CWARN) $$^ -o $$@ -lm
endef

define DEVCON_TEST_RULE
bin/test-devconsole: devconsole/tests/test_devconsole.c devconsole/devconsole.c calc/calc.c $$(OBJS) | bin
	$$(CC) $$(CPPFLAGS) $$(CFLAGS) $$(CWARN) $$^ -o $$@ -lm
endef

$(foreach a,$(filter-out devconsole assistant,$(APPS)),$(eval $(call APP_RULE,$(a))))
$(foreach a,$(filter-out devconsole assistant,$(APPS)),$(eval $(call TEST_RULE,$(a))))
$(eval $(call DEVCON_RULE))
$(eval $(call DEVCON_TEST_RULE))

bin/test-l10n: aura-ui/tests/test_l10n.c $(OBJS) | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CWARN) $^ -o $@ -lm

# assistant additionally links the calculator evaluator + l10n
bin/aura-assistant: assistant/main.c assistant/assistant.c calc/calc.c $(OBJS) | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CWARN) $^ -o $@ -lm
bin/test-assistant: assistant/tests/test_assistant.c assistant/assistant.c calc/calc.c $(OBJS) | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CWARN) $^ -o $@ -lm

test: $(APPS:%=bin/test-%) bin/test-l10n
	@for t in $(APPS:%=bin/test-%) bin/test-l10n; do ./$$t || exit 1; done
	@echo "system-apps: all unit tests passed"

check: test all
	@echo "system-apps: build + tests OK"

# composite screenshot of the whole suite (PNG for the docs)
bin/aura-demo: demo/demo.c $(foreach a,$(APPS),$(a)/$(a).c) $(OBJS) | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CWARN) demo/demo.c \
	    calc/calc.c files/files.c settings/settings.c activity/activity.c \
	    appcenter/appcenter.c update/update.c about/about.c \
	    firewall/firewall.c vault/vault.c crash/crash.c \
	    devconsole/devconsole.c widgets/widgets.c guard/guard.c \
	    $(OBJS) -o $@ -lm

demo: bin/aura-demo
	mkdir -p docs
	./bin/aura-demo docs/system-apps-demo.ppm
	@command -v convert >/dev/null 2>&1 && \
	    convert docs/system-apps-demo.ppm docs/system-apps-demo.png && \
	    echo "demo: docs/system-apps-demo.png written" || \
	    echo "demo: docs/system-apps-demo.ppm written (no ImageMagick)"

clean:
	rm -rf bin
