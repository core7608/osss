# aura-init — the Aura OS init system

Custom PID 1 for Aura OS, written in C, statically linked. No systemd, no
OpenRC, no busybox-init. It owns the boot from the first millisecond and
hands the seat to the `aura-shell` compositor — which renders the
macOS-style login screen. **No display manager exists anywhere in the
stack** (docs/ARCHITECTURE.md §4.6).

## Boot flow

```
firmware → systemd-boot (custom splash) → kernel → aura-init (PID 1)
  stage 0: mount virtual fs, identity, boot log
  stage 1: /etc/aura/init.conf + service files → dependency graph
  stage 2: services start in dependency waves (parallel within a wave,
           readiness contracts: simple / forking / notify)
  stage 3: supervision loop — restart policies with backoff, .aura-crash
           records, poweroff/reboot/emergency-shell signal handling
```

- **Display discipline:** nothing here ever draws to the display. Kernel
  messages are confined to the serial console (`console=ttyS0 quiet`) and
  the framebuffer console never takes over — the screen stays black until
  the compositor renders the login screen.
- **The session service** (`config/services/90-session.service`) launches
  `/usr/bin/aura-shell` once it exists; until then it is skipped (optional)
  and boot completes with the serial console only.

## Service file grammar

`/etc/aura/services/*.service`, `key = value`, `#` comments:

```ini
name     = device
command  = /sbin/mdev
args     = -df
after    = mount          # ordering only
requires = device         # dependency must be UP
before   = session        # reverse ordering
type     = simple|forking|notify
restart  = no|on-failure|always
optional = yes|no         # failure does not degrade the boot target
```

Readiness contracts: `simple` = alive shortly after spawn; `forking` =
original process exited 0 (daemonized); `notify` = wrote `READY=1` on fd 3.
Abnormal deaths are recorded as `.aura-crash` JSON in the crash directory
(default `/run/aura/crash`), with restart backoff (1s doubling, capped at
60s).

## Signals (as PID 1)

| Signal | Action |
|---|---|
| `SIGCHLD` | reap, supervise, restart policy |
| `SIGINT` / `SIGTERM` | clean shutdown → poweroff |
| `SIGUSR2` | reboot |
| `SIGUSR1` | emergency shell on ttyS0 |

## Building and testing

```sh
make            # builds bin/aura-init (host cc; cross-built by Buildroot)
make static     # statically linked (what the image ships)
make check      # unit tests: parser, graph, readiness contracts, dry-run
./bin/aura-init --dry-run --services tests/root/etc/aura/services
```

Installed by the Buildroot package `aura-init` as `/sbin/aura-init` with
`/sbin/init` pointing at it, and `/etc/aura/` carrying `init.conf` plus the
service files.
