# 0003 — Data sources

Date: 2026-12-23 · Status: accepted

Same public endpoints Zapp uses, nothing else:

| Use | Endpoint |
|---|---|
| Stream URL updates | `GET https://api.zapp.mediathekview.de/v1/channelInfoList` → `{id: {streamUrl, name}}` |
| Current show per channel | `GET https://api.zapp.mediathekview.de/v1/shows/{channelId}` → `{shows:[{title, subtitle, description, startTime, endTime}]}` |
| Mediathek search | `POST https://mediathekviewweb.de/api/query` (Content-Type `text/plain`, JSON body: `queries`, `sortBy`, `sortOrder`, `future`, `offset`, `size`, `duration_min`, `duration_max`) |
| Streams / videos / subtitles | the broadcasters' CDNs named in the answers |

- The bundled `data/channels.json` (from Zapp, MIT) is the fallback when the backend is down;
  the last good `channelInfoList` is cached in the app's cache dir.
- User-Agent: `Zappy/<version> (Sailfish OS)` — honest client name so the MediathekView
  operators can tell the traffic apart. No personal data is sent; no analytics.
- Program info is cached until the show's `endTime`, then refetched (only for visible channels,
  at most once a minute per channel).
- Mediathek queries send `"future": false` (Zapp sends `true`): the index holds stray entries
  dated years ahead (2027, 2030 on 2026-12-23) that would otherwise top the newest list.
- `timestamp` is real UTC (Tatort 22 Dec 2026: 19:15 UTC = 20:15 in Berlin); shown in local time.
- Geo-blocking: some streams work only from Germany. The app says so in the error text and FAQ;
  no workaround.
