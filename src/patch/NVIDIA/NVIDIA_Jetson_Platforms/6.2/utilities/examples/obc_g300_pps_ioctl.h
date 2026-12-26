/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * obc_g300_pps_ioctl.h - /dev/ob_cam_pps_ctrl ioctl ABI (userspace copy)
 *
 * Copyright (c) 2023-2025, ORBBEC CORPORATION.  All rights reserved.
 *
 * Keep in sync with the driver header:
 *   Linux_for_Tegra/source/nvidia-oot/include/media/obc_g300_pps.h
 */
#ifndef _OBC_G300_PPS_IOCTL_H_
#define _OBC_G300_PPS_IOCTL_H_

#include <linux/ioctl.h>
#include <linux/types.h>

/* Control device created by the g300 driver */
#define OBC_PPS_CTRL_DEV_NAME "ob_cam_pps_ctrl"

/*
 * Vendor-private ioctl magic (0xB8 is unused in
 * Documentation/userspace-api/ioctl/ioctl-number.rst at the time of writing).
 */
#define OBC_PPS_CTRL_IOC_MAGIC 0xB8

struct obc_pps_ctrl_status {
	__u32 enabled;		/* 1: 1Hz waveform running, 0: stopped */
	__s32 gpio;		/* G7 gpio number, -1: not initialized */
	__u32 period_high_ns;	/* high level duration */
	__u32 period_low_ns;	/* low level duration */
};

#define OBC_PPS_CTRL_IOC_START \
	_IO(OBC_PPS_CTRL_IOC_MAGIC, 0x01)
#define OBC_PPS_CTRL_IOC_STOP \
	_IO(OBC_PPS_CTRL_IOC_MAGIC, 0x02)
#define OBC_PPS_CTRL_IOC_STATUS \
	_IOR(OBC_PPS_CTRL_IOC_MAGIC, 0x03, struct obc_pps_ctrl_status)

#endif /* _OBC_G300_PPS_IOCTL_H_ */
