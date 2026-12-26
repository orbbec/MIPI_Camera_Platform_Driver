#!/bin/sh

set -eu

if [ "$(id -u)" -ne 0 ]; then
	echo "[INFO] Requesting root privileges..."
	exec sudo sh "$0" "$@"
fi

stage="checking camera usage"
trap 'reconnect_status=$?; if [ "$reconnect_status" -ne 0 ]; then
	printf "[FAILED] Camera driver reload failed while %s (exit %s).\n" "$stage" "$reconnect_status" >&2
fi' 0

echo "[1/5] Checking camera usage..."
# Allocated VB2 buffers survive STREAMOFF until the capture application releases
# them. Reloading only the sensor modules cannot reset that busy VI queue.
if ! command -v fuser >/dev/null 2>&1; then
	echo "fuser is required to check camera users; install psmisc before reconnecting." >&2
	exit 1
fi

busy=0
for device in /dev/video* /dev/v4l-subdev* /dev/media*; do
	[ -c "$device" ] || continue
	if fuser -s "$device"; then
		echo "Camera device is in use: $device" >&2
		fuser -v "$device" >&2 || true
		busy=1
	fi
done
if [ "$busy" -ne 0 ]; then
	echo "Stop capture applications and close camera devices before reconnecting." >&2
	exit 1
fi
echo "[OK] Camera devices are idle."

stage="checking module files"
echo "[2/5] Checking module files..."
module_dir="/lib/modules/$(uname -r)/updates/drivers/media/i2c"
for module in obc_max9296 obc_max96712 g300; do
	if [ ! -r "$module_dir/$module.ko" ]; then
		echo "Camera module is missing or unreadable: $module_dir/$module.ko" >&2
		exit 1
	fi
done
echo "[OK] All required module files are available."

stage="unloading camera drivers"
echo "[3/5] Unloading camera drivers..."
for module in g300 obc_max9296 obc_max96712; do
	if [ -d "/sys/module/$module" ]; then
		stage="unloading $module"
		echo "[RUN] Unloading $module..."
		rmmod "$module"
		echo "[OK] Unloaded $module."
	else
		echo "[SKIP] $module is not loaded."
	fi
done

stage="loading camera drivers"
echo "[4/5] Loading camera drivers..."
for module in obc_max9296 obc_max96712 g300; do
	stage="loading $module"
	echo "[RUN] Loading $module..."
	insmod "$module_dir/$module.ko"
	echo "[OK] Loaded $module."
done

stage="checking registered camera nodes"
echo "[5/5] Checking registered camera video nodes..."
node_checks=0
while :; do
	node_count=0
	for name_file in /sys/class/video4linux/video*/name; do
		[ -r "$name_file" ] || continue
		IFS= read -r camera_name < "$name_file" || continue
		case "$camera_name" in
			"vi-output, G300 "*) ;;
			*) continue ;;
		esac
		video_dir=${name_file%/name}
		device="/dev/${video_dir##*/}"
		[ -c "$device" ] || continue
		echo "[OK] Registered $device ($camera_name)."
		node_count=$((node_count + 1))
	done
	[ "$node_count" -eq 0 ] || break
	if [ "$node_checks" -ge 2 ]; then
		echo "[WARN] No camera detected. Drivers reloaded, but no G300 video nodes were found." >&2
		exit 0
	fi
	echo "[INFO] Waiting for camera video nodes..."
	sleep 1
	node_checks=$((node_checks + 1))
done
echo "[OK] Detected $node_count G300 video node(s)."

echo "[SUCCESS] Camera drivers reloaded successfully."
