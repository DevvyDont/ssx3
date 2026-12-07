# The alpha VPS's runtime image (notes/online/ALPHA.md 3.3, round DP).
#
# The Linux ssx3_server is an i386 build linked against Ubuntu 24.04's glibc (it needs GLIBC_2.38; Debian 12 has
# 2.36), so it runs in the build machine's own userland: ubuntu:24.04 with the i386 C and C++ runtimes, plus Python
# for the hub. Nothing of the game is baked in: the release (the server, the hub's code) and the disc are mounted
# read-only at run time (ssx3-hub.service), so the image holds no disc data and can be rebuilt at any time.
#
#   docker build --network host -t ssx3-alpha:current tools/online/vps
FROM ubuntu:24.04

RUN dpkg --add-architecture i386 \
    && apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        libc6:i386 libstdc++6:i386 libgcc-s1:i386 python3 python3-cryptography ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# The game and the hub run as the box's ssx3 user (docker run --user); HOME is the tmpfs.
ENV HOME=/tmp LANG=C.UTF-8 PYTHONDONTWRITEBYTECODE=1 PYTHONUNBUFFERED=1
WORKDIR /tmp
