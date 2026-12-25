Name:       orbite
Summary:    Two-thumb orbital runner
Version:    2.0
Release:    2
License:    GPLv3+
BuildRequires:  pkgconfig(sdl2)
BuildRequires:  desktop-file-utils

%description
Guide a rolling sphere along twelve orbital tracks.

%prep

%build
make clean
make %{?_smp_mflags} CFLAGS="%{optflags}"

%install
install -D -m 755 orbite %{buildroot}%{_bindir}/orbite
install -D -m 644 orbite.desktop %{buildroot}%{_datadir}/applications/orbite.desktop
for s in 86 108 128 172; do
  install -D -m 644 icons/${s}x${s}/orbite.png \
    %{buildroot}%{_datadir}/icons/hicolor/${s}x${s}/apps/orbite.png
done
desktop-file-install --delete-original \
  --dir %{buildroot}%{_datadir}/applications \
  %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%license COPYING
%{_bindir}/orbite
%{_datadir}/applications/orbite.desktop
%{_datadir}/icons/hicolor/*/apps/orbite.png
