# Compiler für den Atari ST. Die Pakete gibt es nur für AMD64, auf einem Mac
# mit Apple-Prozessor laufen sie deshalb per Emulation.
FROM --platform=linux/amd64 ubuntu:24.04@sha256:2cdbdced2e493da98397988c0b9d4da21e8d4e4294a9bda51ee17d2df95e246a

# Paketarchiv von Vincent Rivière, Schlüssel fest vorgegeben
ADD "https://keyserver.ubuntu.com/pks/lookup?op=get&options=mr&search=0xBFD8768B6878C33FDFD082C94AAD3A5DB5690522" /tmp/mintelf.asc
RUN apt-get update \
 && apt-get install -y --no-install-recommends ca-certificates gpg gpg-agent \
 && gpg --batch --with-colons --show-keys /tmp/mintelf.asc \
    | grep -q '^fpr:*BFD8768B6878C33FDFD082C94AAD3A5DB5690522:' \
 && gpg --batch --dearmor -o /usr/share/keyrings/mintelf.gpg /tmp/mintelf.asc \
 && echo "deb [signed-by=/usr/share/keyrings/mintelf.gpg] https://ppa.launchpadcontent.net/vriviere/mintelf/ubuntu noble main" \
    > /etc/apt/sources.list.d/mintelf.list \
 && apt-get update \
 && apt-get install -y --no-install-recommends make \
    gcc-m68k-atari-mintelf=13.3.0-mintelf-20240529-1ppa20240529195026~noble \
    binutils-m68k-atari-mintelf=2.42-mintelf-20240218-1ppa20250527093812~noble \
 && rm -rf /var/lib/apt/lists/* /tmp/mintelf.asc

# Kleine C-Bibliothek des FreeMiNT-Projekts, Stand und Prüfsumme fest vorgegeben
ADD --checksum=sha256:0fb5bd684107e97fc94dfe603025567f9abfbf07a9deaac29d3e74922f5ba752 \
    https://atari.joska.no/snapshots/libcmini/libcmini-0.55-361deb26-mintelf.tar.bz2 /tmp/libcmini.tar.bz2
RUN apt-get update && apt-get install -y --no-install-recommends bzip2 \
 && mkdir -p /opt/libcmini && tar xjf /tmp/libcmini.tar.bz2 -C /opt/libcmini --strip-components=1 \
 && rm -rf /var/lib/apt/lists/* /tmp/libcmini.tar.bz2

WORKDIR /projekt
