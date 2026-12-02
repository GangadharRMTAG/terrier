#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Evident Scientific. All rights reserved.
# OCHSA10 Color Preview Pipeline (kmssink)
# Tested on phyCORE-AM62x (phyboard-lyra-am62xx-3), kernel 6.12.35
# Sensor: OCHSA10-RAMA (OV01A10-based), 800x800, 8-bit Bayer, 1-lane MIPI CSI-2
#
# NOTE: kmssink drives the display directly via DRM/KMS and conflicts with
# Weston holding the display. Stop Weston first: systemctl stop weston

SUBDEV="/dev/v4l-subdev2"
VIDEO="/dev/video0"
MEDIA="/dev/media0"
FRAMERATE="${FPS:-30}/1"

# --- Check module is loaded ---
if ! lsmod | grep -q ochsa10; then
    echo "WARNING: ochsa10 module not loaded. Load with: insmod /path/to/ochsa10.ko"
    echo "Attempting modprobe..."
    modprobe ochsa10 2>/dev/null || true
    sleep 1
    if ! lsmod | grep -q ochsa10; then
        echo "ERROR: ochsa10 module not loaded. Cannot continue."
        exit 1
    fi
fi

# --- Sensor controls (set flip before querying Bayer pattern) ---
v4l2-ctl -d "$SUBDEV" --set-ctrl=horizontal_flip=1
v4l2-ctl -d "$SUBDEV" --set-ctrl=analogue_gain=3968
v4l2-ctl -d "$SUBDEV" --set-ctrl=exposure=400
v4l2-ctl -d "$SUBDEV" --set-ctrl=red_balance=384
v4l2-ctl -d "$SUBDEV" --set-ctrl=blue_balance=340

echo "Controls set:"
v4l2-ctl -d "$SUBDEV" --get-ctrl=horizontal_flip,vertical_flip,analogue_gain,exposure,red_balance,blue_balance

# --- Query Bayer mbus code for current flip state ---
MBUS_CODE=$(media-ctl -d "$MEDIA" --get-v4l2 "'ochsa10 1-0036':0" | sed -n 's/.*fmt:\([A-Z0-9_]*\).*/\1/p' | head -1)
case "$MBUS_CODE" in
    SBGGR8_1X8*) BAYER_FMT="bggr" ;;
    SGBRG8_1X8*) BAYER_FMT="gbrg" ;;
    SRGGB8_1X8*) BAYER_FMT="rggb" ;;
    SGRBG8_1X8*) BAYER_FMT="grbg" ;;
    *) BAYER_FMT="bggr" ;;
esac

# --- Configure media pipeline for 8-bit output ---
echo "Configuring media pipeline (${MBUS_CODE})..."
media-ctl -d "$MEDIA" -V "'ochsa10 1-0036':0 [fmt:${MBUS_CODE}/800x800 field:none]"
media-ctl -d "$MEDIA" -V "'cdns_csi2rx.30101000.csi-bridge':0 [fmt:${MBUS_CODE}/800x800 field:none]"
media-ctl -d "$MEDIA" -V "'30102000.ticsi2rx':0 [fmt:${MBUS_CODE}/800x800 field:none]"

# --- Set sensor frame interval (VTS) to match requested fps ---
v4l2-ctl -d "$SUBDEV" --set-subdev-fps "pad=0,fps=${FPS:-30}"

# --- Launch color preview (native 8-bit, no userspace conversion needed) ---
echo "Starting live preview via KMS (Ctrl+C to stop)..."
gst-launch-1.0 v4l2src device="$VIDEO" \
    ! "video/x-bayer,format=${BAYER_FMT},width=800,height=800,framerate=${FRAMERATE}" \
    ! superpixel_demosaic_800_800 \
    ! queue max-size-buffers=3 \
    ! "video/x-raw,format=${BAYER_FMT},width=400,height=400,framerate=${FRAMERATE}" \
    ! videoconvert \
    ! kmssink driver-name=tidss sync=false
