# 0001 — Stack: Qt/C++ and QML, no Rust core

Date: 2026-12-23 · Status: accepted

## Context

The maintainer's other apps (spotime, threesea) use a Rust core behind a C ABI, a Qt/C++ bridge
and Silica QML. They needed Rust for librespot and libthreema. Zappy needs: HTTPS + JSON
(two REST APIs), SQLite, a download manager, an HLS playlist parser, a subtitle parser and video
playback.

## Decision

Plain Qt 5.6 / C++14 for the logic (QNetworkAccessManager, QJsonDocument, QtSql, QXmlStreamReader)
and Sailfish Silica QML for the UI. Playback through QtMultimedia from QML.

## Why

- Everything needed is in Qt 5.6 and on Jolla's Harbour allowed-library list (Qt5Network,
  Qt5Sql, Qt5Multimedia, Qt5Xml). No extra dependency at all.
- Chum's OBS builds it with plain qmake in a minute: no vendored crates, no Rust 1.75 limits,
  no 30-minute OBS timeouts (spotime docs/chum.md).
- One language boundary less: no JSON-over-FFI protocol, models are QAbstractListModels that QML
  binds to directly.
- Build in the coderus SDK image takes about a minute per architecture.

## Consequences

- No Rust toolchain in the Docker image; the plain `coderus/sailfishos-platform-sdk` image
  suffices.
- Unit-testable logic (HLS parser, subtitle parser, query builder) lives in small classes with
  a QtTest target that runs in the SDK image.
