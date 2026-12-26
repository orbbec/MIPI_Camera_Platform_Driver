#!/bin/bash

EXPECTED_KERNEL_PATTERN="5.15.148-tegra"
EXPECTED_JETPACK="JetPack 6.2"
KVER=$(uname -r)

check_kernel_version()
{
    case "$KVER" in
        5.15.148-tegra)
            ;;
        *)
            echo "ERROR: unsupported Linux kernel version: $KVER" >&2
            echo "This driver package is built for ${EXPECTED_JETPACK} / Linux ${EXPECTED_KERNEL_PATTERN}." >&2
            echo "Refusing to install to avoid mixing kernel modules across JetPack versions." >&2
            exit 1
            ;;
    esac
}

check_kernel_version

if [ -e /boot/tegra234-camera-g300-overlay.dtbo ];then
    sudo rm /boot/tegra234-camera-g300-overlay.dtbo
fi
if [ -e /lib/modules/${KVER}/updates/drivers/media/i2c/max96712_orb.ko ];then
    sudo rm /lib/modules/${KVER}/updates/drivers/media/i2c/max96712_orb.ko
fi

sudo cp tegra234-p3737-camera-g300-fg96-obcam-thin-overlay.dtbo /boot/tegra234-p3737-camera-g300-overlay.dtbo

## copy tegra-camera.ko file ##
tegra_camera_dir=/lib/modules/${KVER}/updates/drivers/media/platform/tegra/camera
if [ ! -f $tegra_camera_dir/tegra-camera.ko.orig ];then
    echo "bakckup tegra-camera.ko"
    sudo cp $tegra_camera_dir/tegra-camera.ko $tegra_camera_dir/tegra-camera.ko.orig
fi
sudo cp tegra-camera.ko $tegra_camera_dir

# enable metadata:
## copy videodev.ko file ##
videodev_dir=/lib/modules/${KVER}/kernel/drivers/media/v4l2-core
if [ ! -f $videodev_dir/videodev.ko.orig ];then
    echo "bakckup videodev.ko"
    sudo cp $videodev_dir/videodev.ko $videodev_dir/videodev.ko.orig
fi
sudo cp videodev.ko $videodev_dir

## copy capture-ivc.ko file ##
capture_ivc_dir=/lib/modules/${KVER}/updates/drivers/platform/tegra/rtcpu
if [ ! -f $capture_ivc_dir/capture-ivc.ko.orig ];then
    echo "bakckup capture-ivc.ko"
    sudo cp $capture_ivc_dir/capture-ivc.ko $capture_ivc_dir/capture-ivc.ko.orig
fi
sudo cp capture-ivc.ko $capture_ivc_dir

## copy nvhost-nvcsi-t194.ko file ##
nvhost_nvcsi_t194_dir=/lib/modules/${KVER}/updates/drivers/video/tegra/host/nvcsi/
if [ ! -f $nvhost_nvcsi_t194_dir/nvhost-nvcsi-t194.ko.orig ];then
    echo "bakckup nvhost-nvcsi-t194.ko"
    sudo cp $nvhost_nvcsi_t194_dir/nvhost-nvcsi-t194.ko $nvhost_nvcsi_t194_dir/nvhost-nvcsi-t194.ko.orig
fi
sudo cp nvhost-nvcsi-t194.ko $nvhost_nvcsi_t194_dir

# copy dtb
if [ -e /boot/dtb/kernel_tegra234-p3737-0000+p3701-0000-nv.dtb ]; then
    if [ ! -f "/boot/dtb/kernel_tegra234-p3737-0000+p3701-0000-nv.dtb.orig" ];then
        echo "bakckup DTB"
        sudo cp /boot/dtb/kernel_tegra234-p3737-0000+p3701-0000-nv.dtb /boot/dtb/kernel_tegra234-p3737-0000+p3701-0000-nv.dtb.orig
    fi
    sudo cp tegra234-p3737-0000+p3701-0000-nv.dtb /boot/dtb/kernel_tegra234-p3737-0000+p3701-0000-nv.dtb
fi

if [ -e /boot/dtb/kernel_tegra234-p3737-0000+p3701-0005-nv.dtb ]; then
    if [ ! -f "/boot/dtb/kernel_tegra234-p3737-0000+p3701-0005-nv.dtb.orig" ];then
        echo "bakckup DTB"
        sudo cp /boot/dtb/kernel_tegra234-p3737-0000+p3701-0005-nv.dtb /boot/dtb/kernel_tegra234-p3737-0000+p3701-0005-nv.dtb.orig
    fi
    sudo cp tegra234-p3737-0000+p3701-0005-nv.dtb /boot/dtb/kernel_tegra234-p3737-0000+p3701-0005-nv.dtb
fi

sudo cp obc_max9296.ko /lib/modules/${KVER}/updates/drivers/media/i2c/
sudo cp obc_max96712.ko /lib/modules/${KVER}/updates/drivers/media/i2c/
sudo cp g300.ko /lib/modules/${KVER}/updates/drivers/media/i2c/
sudo cp obcam.ko /lib/modules/${KVER}/updates/drivers/media/i2c/
sudo cp obc_cam_sync.ko /lib/modules/${KVER}/updates/drivers/misc/

sudo /opt/nvidia/jetson-io/config-by-hardware.py -n 2="Jetson Orbbec Camera G300 obcam thin"
sudo depmod


