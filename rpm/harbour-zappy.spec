# SPDX-License-Identifier: GPL-3.0-only
Name:       harbour-zappy
Summary:    German public television: live streams and Mediathek
Version:    0.3.3
Release:    1
License:    GPLv3
URL:        https://github.com/huggymann/harbour-zappy
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
Requires:   qt5-qtmultimedia
Requires:   qt5-qtdeclarative-import-multimedia
Requires:   nemo-qml-plugin-notifications-qt5
# Lock screen and headset controls (MPRIS).
Requires:   amber-qml-plugin-mpris
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5Network)
BuildRequires:  pkgconfig(Qt5Sql)
BuildRequires:  pkgconfig(Qt5Xml)
BuildRequires:  pkgconfig(Qt5Concurrent)
BuildRequires:  pkgconfig(gobject-2.0)
BuildRequires:  desktop-file-utils

%description
Watch German public television on Sailfish OS: live streams of 30
channels (ARD, ZDF, arte, 3sat, the regional channels and more) with the
current programme, and the Mediathek of the public broadcasters: search,
stream in your chosen quality with subtitles, download for offline viewing,
bookmarks and continue watching. Inspired by the Android app Zapp. Not
affiliated with MediathekView, Zapp or any broadcaster.

# Metadata for SailfishOS:Chum (github.com/sailfishos-chum/main, Metadata.md).
%if 0%{?_chum}
Title: Zappy
Type: desktop-application
Categories:
 - AudioVideo
 - Video
 - TV
 - Player
Custom:
  Repo: https://github.com/huggymann/harbour-zappy
PackageIcon: https://github.com/huggymann/harbour-zappy/raw/main/icons/172x172/harbour-zappy.png
Screenshots:
 - https://github.com/huggymann/harbour-zappy/raw/main/docs/screenshots/live.png
 - https://github.com/huggymann/harbour-zappy/raw/main/docs/screenshots/mediathek.png
 - https://github.com/huggymann/harbour-zappy/raw/main/docs/screenshots/show.png
AIRating: V
AINote: Written with Claude (Anthropic) under the maintainer's direction; tested on a phone
Links:
  Homepage: https://github.com/huggymann/harbour-zappy
  Help: https://github.com/huggymann/harbour-zappy#faq
  Bugtracker: https://github.com/huggymann/harbour-zappy/issues
%endif

%prep
%setup -q -n %{name}-%{version}

%build
%qmake5
%make_build

%install
%qmake5_install
strip %{buildroot}%{_bindir}/%{name}
desktop-file-install --delete-original --dir %{buildroot}%{_datadir}/applications \
    %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png

%changelog
* Wed Dec 30 2026 Zappy contributors - 0.3.3-1
- Mediathek: shows online before their TV date (search; filter switch on the newest list)
* Sun Dec 27 2026 Zappy contributors - 0.3.2-1
- Mediathek buffer and seek-bar line on Sailfish OS 5.2 (playbin3); 10 min Mediathek buffer
* Sun Dec 27 2026 Zappy contributors - 0.3.1-1
- Picture timed from its PTS; video decoder setting; play while downloading; 2 min Mediathek
  buffer shown in the seek bar, jumps within it; no stutter during downloads; same tab menu
* Thu Dec 24 2026 Zappy contributors - 0.3.0-1
- 30 s buffer; sound and picture in step on live TV; full picture width; less mobile data
* Wed Dec 23 2026 Zappy contributors - 0.2.0-1
- Download quality of its own, preset in Settings, changeable per show
* Wed Dec 23 2026 Zappy contributors - 0.1.0-1
- First version: live TV, Mediathek, downloads; German and English
