/*
 * pps_ctrl_example.c - G300 PPS output start/stop via /dev/ob_cam_pps_ctrl
 *
 * Copyright (c) 2023-2025, ORBBEC CORPORATION.  All rights reserved.
 *
 * The standard PPS API (/dev/ppsX) can only read event timestamps; it has no
 * enable/disable command.  The g300 driver therefore exposes a separate
 * control node /dev/ob_cam_pps_ctrl:
 *
 *   ioctl(fd, OBC_PPS_CTRL_IOC_START)           start 1Hz output
 *   ioctl(fd, OBC_PPS_CTRL_IOC_STOP)            stop (G7 kept low)
 *   ioctl(fd, OBC_PPS_CTRL_IOC_STATUS, &status) query state
 *
 * Build on the Jetson board:
 *   make pps_ctrl_example
 *
 * Usage (root only, node mode is 0600):
 *   ./pps_ctrl_example start
 *   ./pps_ctrl_example stop
 *   ./pps_ctrl_example status
 *   ./pps_ctrl_example start -d /dev/ob_cam_pps_ctrl
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "obc_g300_pps_ioctl.h"

static int pps_ctrl_do_start(int fd)
{
	if (ioctl(fd, OBC_PPS_CTRL_IOC_START) < 0)
	{
		fprintf(stderr, "OBC_PPS_CTRL_IOC_START failed: %s\n", strerror(errno));
		return -1;
	}

	printf("PPS output started (1Hz, 50%% duty)\n");
	return 0;
}

static int pps_ctrl_do_stop(int fd)
{
	if (ioctl(fd, OBC_PPS_CTRL_IOC_STOP) < 0)
	{
		fprintf(stderr, "OBC_PPS_CTRL_IOC_STOP failed: %s\n", strerror(errno));
		return -1;
	}

	printf("PPS output stopped (G7 kept low)\n");
	return 0;
}

static int pps_ctrl_do_status(int fd)
{
	struct obc_pps_ctrl_status status;

	memset(&status, 0, sizeof(status));
	if (ioctl(fd, OBC_PPS_CTRL_IOC_STATUS, &status) < 0)
	{
		fprintf(stderr, "OBC_PPS_CTRL_IOC_STATUS failed: %s\n", strerror(errno));
		return -1;
	}

	printf("enabled=%u gpio=%d period_high=%uns period_low=%uns\n",
	       status.enabled, status.gpio,
	       status.period_high_ns, status.period_low_ns);
	return 0;
}

static void usage(const char *prog)
{
	fprintf(stderr,
		"usage: %s [start|stop|status] [-d /dev/%s]\n",
		prog, OBC_PPS_CTRL_DEV_NAME);
}

int main(int argc, char **argv)
{
	const char *device = "/dev/" OBC_PPS_CTRL_DEV_NAME;
	const char *cmd = "status";
	int fd;
	int ret;

	if (argc > 1)
	{
		cmd = argv[1];
	}
	if (argc > 3 && strcmp(argv[2], "-d") == 0)
	{
		device = argv[3];
	}

	fd = open(device, O_RDWR);
	if (fd < 0)
	{
		fprintf(stderr, "open %s failed: %s\n", device, strerror(errno));
		return 1;
	}

	if (strcmp(cmd, "start") == 0)
	{
		ret = pps_ctrl_do_start(fd);
	}
	else if (strcmp(cmd, "stop") == 0)
	{
		ret = pps_ctrl_do_stop(fd);
	}
	else if (strcmp(cmd, "status") == 0)
	{
		ret = pps_ctrl_do_status(fd);
	}
	else
	{
		usage(argv[0]);
		ret = -1;
	}

	close(fd);
	return ret == 0 ? 0 : 1;
}
