#!/bin/sh
# Run on Jetson after the g300 driver has created its PPS nodes.
set -eu

usage()
{
	printf '用法：sh pps.sh start|stop|status（只能传一个参数）\n' >&2
}

if [ "$#" -ne 1 ]; then
	usage
	exit 1
fi

case "$1" in
	start|stop|status) ;;
	*) usage; exit 1 ;;
esac

script_dir=$(CDPATH= cd "$(dirname "$0")" && pwd)
if [ -f "$script_dir/pps_ctrl_example.c" ]; then
	examples_dir=$script_dir
elif [ -f "$script_dir/examples/pps_ctrl_example.c" ]; then
	examples_dir=$script_dir/examples
elif [ -f "$script_dir/utilities/examples/pps_ctrl_example.c" ]; then
	examples_dir=$script_dir/utilities/examples
else
	printf '找不到 pps_ctrl_example.c，请将示例源码一起复制到 Jetson。\n' >&2
	exit 1
fi

run_as_root()
{
	if [ "$(id -u)" -eq 0 ]; then
		"$@"
	else
		sudo "$@"
	fi
}

if [ ! -e /dev/ob_cam_pps_ctrl ]; then
	printf '找不到 /dev/ob_cam_pps_ctrl：驱动尚未创建控制节点，请先检查相机探测和 PPS 初始化日志。\n' >&2
	exit 1
fi

if [ ! -x "$examples_dir/pps_ctrl_example" ]; then
	make -B -C "$examples_dir" pps_ctrl_example
fi

run_as_root chmod 666 /dev/ob_cam_pps_ctrl
if [ -e /dev/ob_cam_pps ]; then
	run_as_root chmod 666 /dev/ob_cam_pps
fi

"$examples_dir/pps_ctrl_example" "$1"
