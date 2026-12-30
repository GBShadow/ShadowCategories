# LESSONS - auto-maintained by scripts/lessons.py

> Machine-owned. Do NOT hand-edit. Changes are overwritten on the next `lessons.py` write.
> Canonical state lives in `.specs/lessons.json`. Edit lessons only via the script.
> promote_threshold=2 distinct features · window_days=45 · quarantine_threshold=2

## Confirmed (load these at Specify/Design)

Corroborated across multiple features. Safe to apply as guidance.

_none_

## Candidates (under observation - do NOT load as guidance yet)

Seen once or not yet corroborated. Tracked, not trusted.

### L-001 - Never trust legacy comments claiming 6.30+/6.6x modules removed fixed slot limits; verify binary bounds on real hardware before shipping patches.
- signal: `ac_gap` · recurrence: 1 feature(s) · scope: `psp-vsh` · harmful: 0
- features: modernizacao-category-lite
- evidence: mode.c:190 (psp-vsh)
- last seen: 2026-12-30T14:49:37Z

### L-002 - Size shared global path buffers with explicit margin and use snprintf; a 1-byte NUL overflow in BSS silently zeroes the adjacent struct field.
- signal: `ac_gap` · recurrence: 1 feature(s) · scope: `c-buffers` · harmful: 0
- features: modernizacao-category-lite
- evidence: filter.c:90 (c-buffers)
- last seen: 2026-12-30T14:49:37Z

## Quarantined (failed when applied - ignore)

A confirmed lesson that recurred alongside failure. Kept for the maintainer to review.

_none_
