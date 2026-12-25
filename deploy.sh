#!/bin/bash
# Build Orbite with the Sailfish SDK, install it on the phone and start it.
set -e
cd "$(dirname "$0")"
APP=orbite
PHONE=${PHONE:-$(head -1 .phone 2>/dev/null)}
: "${PHONE:?set PHONE=<phone IP> or write it in .phone}"

sfdk -c target=SailfishOS-5.1.0.11-aarch64 build
RPM=$(ls -t RPMS/*.aarch64.rpm | head -1)

scp "$RPM" root@$PHONE:/root/
ssh root@$PHONE "killall $APP 2>/dev/null; sleep 1; pkcon -y install-local /root/$(basename "$RPM")"
ssh defaultuser@$PHONE "gio launch /usr/share/applications/$APP.desktop >/dev/null 2>&1 </dev/null; sleep 3; pidof orbite"
