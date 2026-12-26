# Führt die Windows-Version ohne Windows aus, nur für Tests.
FROM --platform=linux/amd64 ubuntu:24.04@sha256:541f4bc68ba6724c7bbf055e3f8e9fd1be134f690a5521a22e7904249ed82f09

RUN apt-get update \
 && apt-get install -y --no-install-recommends wine64 wine \
 && rm -rf /var/lib/apt/lists/*

# Leere Windows-Umgebung vorbereiten, das dauert beim ersten Mal. Die Dateien
# sind erst vollständig, wenn sich der Hintergrunddienst beendet hat.
ENV WINEDEBUG=-all WINEDLLOVERRIDES=mscoree,mshtml= WINEARCH=win64
RUN export WINEPREFIX=/opt/wine; wineboot --init; /usr/lib/wine/wineserver -w; \
    test -f /opt/wine/system.reg && chmod -R a+rX /opt/wine

WORKDIR /projekt
