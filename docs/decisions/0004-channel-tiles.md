# 0004 — Channel tiles without broadcaster logos

Date: 2026-12-23 · Status: accepted

Zapp shows the broadcasters' logos (vector drawables). Those are trademarks of the broadcasters.
For a Store app we draw our own tiles instead: the channel's brand colour (from `channels.json`)
as background, the channel name in bold, the running show and a progress bar below. This reads
like Zapp's grid, works in light and dark ambiences, and needs no permission from anybody.
