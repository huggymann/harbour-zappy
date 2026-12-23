# 0006 — One package for the Jolla Store and Chum

Date: 2026-12-23 · Status: accepted

Everything Zappy uses is on Jolla's allowed lists, so there is no need for a "lite" Store
flavour (as threesea has). The same spec builds on Chum's OBS. Chum metadata sits in the spec's
`%description` under `%if 0%{?_chum}` (ignored elsewhere). Every RPM is checked with Jolla's
`rpmvalidation` (in the SDK image) in CI, so a disallowed import shows on the push that adds it.
