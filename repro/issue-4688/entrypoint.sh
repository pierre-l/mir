#!/bin/bash
set -e

# Runtime directory for Wayland sockets
export XDG_RUNTIME_DIR=/tmp/xdg-runtime-$(id -u)
mkdir -p "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"

# Use software rendering only if no GPU is available
if [ ! -d /dev/dri ]; then
    export LIBGL_ALWAYS_SOFTWARE=1
    echo "No GPU detected, using software rendering (slow)"
fi
export DISPLAY=:99

# Start virtual X11 display
Xvfb :99 -screen 0 1920x1080x24 +extension GLX &
sleep 2

# Start VNC server with performance tuning
# -ncache: client-side pixel caching (biggest win)
# -threads: threaded event handling
# -defer/wait: reduce latency for updates
x11vnc -display :99 -forever -nopw -shared -rfbport 5900 \
    -threads -defer 5 -wait 5 -noxdamage \
    -clip 1920x1080+0+0 \
    >/dev/null 2>&1 &
sleep 1

# Start Mir compositor nested on X11
miral-shell \
    --x11-output 1920x1080 \
    --add-wayland-extensions all &
MIR_PID=$!
sleep 3

# Find the Wayland socket Mir created
for sock in "$XDG_RUNTIME_DIR"/wayland-*; do
    [ -S "$sock" ] && export WAYLAND_DISPLAY=$(basename "$sock") && break
done

if [ -z "$WAYLAND_DISPLAY" ]; then
    echo "ERROR: Mir did not create a Wayland socket"
    exit 1
fi

echo "Mir compositor running, Wayland socket: $WAYLAND_DISPLAY"

# Launch Chrome as a Wayland client (unset DISPLAY to prevent X11 fallback)
env -u DISPLAY google-chrome-stable \
    --no-sandbox \
    --disable-dev-shm-usage \
    --ozone-platform=wayland \
    --no-first-run \
    --no-default-browser-check \
    "about:blank" &

cat <<'EOF'

=============================================
 Issue #4688 reproduction environment ready
 VNC: connect to localhost:5900

 To reproduce:
  1. Navigate to any page with an HTML5 video
  2. Click the video's fullscreen button
  3. Bug: the entire Chrome window goes
     fullscreen instead of just the video
=============================================

EOF

wait $MIR_PID
