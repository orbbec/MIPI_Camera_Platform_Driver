#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <linux/pps.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

typedef struct
{
    int pps_fd;
    unsigned int last_pps_sequence;
} PpsReader;

static bool pps_open(PpsReader *reader, const char *device)
{
    struct pps_kparams pps_kpara;
    int ret;

    if (reader == NULL || device == NULL)
    {
        fprintf(stderr, "invalid argument\n");
        return false;
    }

    reader->pps_fd = open(device, O_RDWR | O_NOCTTY);
    if (reader->pps_fd < 0)
    {
        fprintf(stderr, "open %s failed: %s\n", device, strerror(errno));
        return false;
    }

    ret = ioctl(reader->pps_fd, PPS_GETPARAMS, &pps_kpara);
    if (ret < 0)
    {
        fprintf(stderr, "PPS_GETPARAMS ioctl failed: %s\n", strerror(errno));
        close(reader->pps_fd);
        reader->pps_fd = -1;
        return false;
    }

    printf("PPS device opened successfully - api_version=%d, mode=0x%x\n",
           pps_kpara.api_version, pps_kpara.mode);

    reader->last_pps_sequence = 0;
    return true;
}

static void pps_close(PpsReader *reader)
{
    if (reader == NULL)
    {
        return;
    }

    if (reader->pps_fd >= 0)
    {
        close(reader->pps_fd);
        reader->pps_fd = -1;
    }

    printf("PPS device closed\n");
}

/* timestamp_us is raw PPS assert timestamp in microseconds. */
static int pps_read(PpsReader *reader, uint64_t *timestamp_us, int timeout_ms)
{
    int ret;
    struct pps_fdata fdata;

    if (reader == NULL || timestamp_us == NULL)
    {
        fprintf(stderr, "invalid argument\n");
        return -1;
    }

    if (reader->pps_fd < 0)
    {
        fprintf(stderr, "PPS device not opened\n");
        return -1;
    }

    memset(&fdata, 0, sizeof(fdata));
    fdata.timeout.sec = timeout_ms / 1000;
    fdata.timeout.nsec = (timeout_ms % 1000) * 1000000;
    fdata.timeout.flags = 0;

    ret = ioctl(reader->pps_fd, PPS_FETCH, &fdata);
    if (ret < 0)
    {
        fprintf(stderr, "PPS_FETCH ioctl failed: %s\n", strerror(errno));
        return -1;
    }

    //只使用assert_sequence上升沿事件
    if (reader->last_pps_sequence >= fdata.info.assert_sequence)
    {
        printf("PPS clear event (no new assert) - seq=%u, clear_ts=%lld.%09d\n",
               fdata.info.assert_sequence,
               (long long)fdata.info.clear_tu.sec, fdata.info.clear_tu.nsec);

        return -1;
    }

    printf("PPS event - seq=%u, assert_ts=%lld.%09d, clear_ts=%lld.%09d\n",
           fdata.info.assert_sequence,
           (long long)fdata.info.assert_tu.sec, fdata.info.assert_tu.nsec,
           (long long)fdata.info.clear_tu.sec, fdata.info.clear_tu.nsec);

    *timestamp_us = (uint64_t)fdata.info.assert_tu.sec * 1000000ULL +
                    (uint64_t)fdata.info.assert_tu.nsec / 1000ULL;
    reader->last_pps_sequence = fdata.info.assert_sequence;
    return 0;
}

/*
 * ===========================================================================
 * PPS 输出启停与固定设备名（参考说明，仅注释，不参与编译）
 * ===========================================================================
 *
 * PPS 的 1Hz 输出由驱动提供的控制节点 /dev/ob_cam_pps_ctrl 启停（ioctl）：
 *   - OBC_PPS_CTRL_IOC_START：启动输出（1Hz，50% 占空比）；
 *   - OBC_PPS_CTRL_IOC_STOP：停止输出（G7 保持低电平）；
 *   - OBC_PPS_CTRL_IOC_STATUS：查询运行状态 / GPIO / 周期；
 *   - 所有相机共用同一根 G7，任一进程调用都全局生效；
 *   - 注意：标准 PPS 接口（/dev/ppsX 的 PPS_FETCH 等）只读事件时间戳，
 *     没有启停命令；/dev/ob_cam_pps 与 /dev/ppsX 是同一个 PPS 设备
 *     （相同 dev_t，fops 属于 PPS 核心），同样不能启停。
 *
 * 相关节点：
 *   /dev/ppsN            PPS 核心设备，读事件时间戳（编号不固定）；
 *   /dev/ob_cam_pps      /dev/ppsN 的固定名别名（同 dev_t，PPS ioctl 完全一致），
 *                        无需 udev 规则或额外安装脚本；
 *   /dev/ob_cam_pps_ctrl 启停/状态控制节点（本驱动私有 ioctl，权限 0600）。
 *   本程序默认打开 /dev/ob_cam_pps 读时间戳（仍可用命令行参数覆盖）。
 *
 * 方法一：命令行（调试/脚本，推荐；源码见 pps_ctrl_example.c）
 *   sudo ./pps_ctrl_example start     # 启动 PPS
 *   sudo ./pps_ctrl_example stop      # 停止 PPS
 *   sudo ./pps_ctrl_example status    # 查询状态
 *   （控制节点权限 0600，均需 root）
 *
 * 方法二：C 程序（把下面代码从注释中拷出即可使用；ABI 见
 *         obc_g300_pps_ioctl.h，与驱动头文件 obc_g300_pps.h 保持一致）
 *
 *   #include <fcntl.h>
 *   #include <sys/ioctl.h>
 *   #include <unistd.h>
 *
 *   #define OBC_PPS_CTRL_IOC_MAGIC 0xB8
 *   #define OBC_PPS_CTRL_IOC_START  _IO(OBC_PPS_CTRL_IOC_MAGIC, 0x01)
 *   #define OBC_PPS_CTRL_IOC_STOP   _IO(OBC_PPS_CTRL_IOC_MAGIC, 0x02)
 *
 *   // on: 1 = 启动 PPS 输出，0 = 停止 PPS 输出；返回 0 表示成功
 *   static int pps_output_set(int on)
 *   {
 *       int fd, ret;
 *
 *       fd = open("/dev/ob_cam_pps_ctrl", O_RDWR);
 *       if (fd < 0)
 *           return -1;
 *
 *       ret = ioctl(fd, on ? OBC_PPS_CTRL_IOC_START : OBC_PPS_CTRL_IOC_STOP);
 *       close(fd);
 *       return ret;
 *   }
 *
 * 兼容说明：原 V4L2 控件 G2R_PPS_OUTPUT（v4l2-ctl -c g2r_pps_output=1/0）
 *   保留可用，内部走同一份 start/stop 实现；新代码建议直接用控制节点。
 */

int main(int argc, char **argv)
{
    /* 固定设备名由 g300 驱动创建（见上方注释），仍可用 argv 覆盖 */
    const char *device = "/dev/ob_cam_pps";
    int timeout_ms = 1500;
    int event_count = 1000;
    int i;
    PpsReader reader = {.pps_fd = -1, .last_pps_sequence = 0};

    if (argc > 1)
    {
        device = argv[1];
    }
    if (argc > 2)
    {
        timeout_ms = atoi(argv[2]);
    }
    if (argc > 3)
    {
        event_count = atoi(argv[3]);
    }

    printf("Try open PPS device: %s, timeout_ms=%d, event_count=%d\n",
           device, timeout_ms, event_count);

    if (!pps_open(&reader, device))
    {
        return 1;
    }

    for (i = 0; i < event_count; ++i)
    {
        uint64_t timestamp_us = 0;
        if (pps_read(&reader, &timestamp_us, timeout_ms) == 0)
        {
            printf("PPS raw timestamp_us = %" PRIu64 "\n", timestamp_us);
        }
    }

    pps_close(&reader);
    return 0;
}
