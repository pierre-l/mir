FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

# Add Mir team PPA for up-to-date packages
RUN apt-get update && \
    apt-get install -y software-properties-common && \
    add-apt-repository -y ppa:mir-team/release && \
    apt-get update

# Mir compositor + X11 nested platform + VNC
RUN apt-get install -y --no-install-recommends \
    mir-demos \
    mir-graphics-drivers-desktop \
    libgl1-mesa-dri \
    xvfb \
    x11vnc \
    dbus-x11 \
    wget \
    ca-certificates \
    fonts-liberation \
    && rm -rf /var/lib/apt/lists/*

# Google Chrome (Wayland-capable)
RUN wget -q https://dl.google.com/linux/direct/google-chrome-stable_current_amd64.deb && \
    apt-get update && \
    apt-get install -y ./google-chrome-stable_current_amd64.deb && \
    rm -f google-chrome-stable_current_amd64.deb && \
    rm -rf /var/lib/apt/lists/*

# Non-root user (Chrome refuses --no-sandbox as root)
RUN groupadd -f render && useradd -m -s /bin/bash -G video,render user
COPY entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh

EXPOSE 5900

USER user
ENTRYPOINT ["/entrypoint.sh"]
