# Baut und testet die Linux-Versionen, für AMD64 und ARM64. Das Ergebnis läuft
# ab glibc 2.39 (Ubuntu 24.04, Debian 13).
FROM ubuntu:24.04@sha256:541f4bc68ba6724c7bbf055e3f8e9fd1be134f690a5521a22e7904249ed82f09

RUN apt-get update \
 && apt-get install -y --no-install-recommends gcc g++ libc6-dev make cmake pkg-config \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev \
    libxtst-dev libxkbcommon-dev libwayland-dev wayland-protocols libdecor-0-dev \
    libgl1-mesa-dev libegl1-mesa-dev libgles2-mesa-dev libdrm-dev libgbm-dev \
    libasound2-dev libpulse-dev libdbus-1-dev libudev-dev \
 && rm -rf /var/lib/apt/lists/*

# SDL3 gibt es für Ubuntu 24.04 nicht als Paket. Fest eingebunden (statisch),
# damit das Spiel ohne weitere Dateien startet.
ADD --checksum=sha256:60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427 \
    https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz /tmp/sdl.tar.gz
RUN mkdir /tmp/sdl && tar xzf /tmp/sdl.tar.gz -C /tmp/sdl --strip-components=1 \
 && cmake -S /tmp/sdl -B /tmp/sdl/bau -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=OFF \
    -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DCMAKE_INSTALL_PREFIX=/usr/local \
 && cmake --build /tmp/sdl/bau -j "$(nproc)" \
 && cmake --install /tmp/sdl/bau \
 && rm -rf /tmp/sdl /tmp/sdl.tar.gz

WORKDIR /projekt
