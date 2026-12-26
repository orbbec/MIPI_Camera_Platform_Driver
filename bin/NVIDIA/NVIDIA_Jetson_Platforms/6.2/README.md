# ORBBEC camera driver for GMSL

## Install G335Lg/G345Lg driver to Jetson

The JetPack 6.2 v1.2.25 driver also supports Gemini 309G, Gemini 338Lg, P157G and P257G cameras.
The installation scripts check that the Jetson is running kernel `5.15.148-tegra`.

Copy `gmsl-driver-jetson-v1.2.25(JP6.2).zip` to the target Jetson and extract it in an empty directory.

```bash
unzip 'gmsl-driver-jetson-v1.2.25(JP6.2).zip'
cd gmsl-driver-jetson
```

Run **only one** of the following scripts. Choose the one that matches your Jetson, deserializer board and camera configuration.

```bash
# AGX_Orin + G335Lg/G345Lg/G305g/G301g + FG96_8CH_GMSL (EVK): if use FG96_8CH_GMSL_V2 Dser board and use PWM01/TSC3 generate multi-camera synchronization signals.
sh copy_to_target_agx_orin_fg96.sh
 
# AGX_Orin + G335Lg/G345Lg/G305g/G301g + LI-JAG-ADP-GMSL2-8CH: if use Leopard LI-JAG-ADP-GMSL2-8CH Dser board and use TSC1 generate multi-camera synchronization signals.
sh copy_to_target_agx_orin_leopard.sh

# AGX_Orin + G335Lg/G345Lg/G305g/G301g + LI-JAG-ADP-GMSL2-8CH: If use LI-JAG-ADP-GMSL2-8CH Dser board, use TSC1 generate multi-camera synchronization signals and G335Lg place the Metadata data in the first row of the image.
sh copy_to_target_agx_orin_nomtd_leopard.sh

# AGX_Orin + G335Lg/G345Lg/G305g/G301g + FG12-16CH: Use the FG12-16CH Dser board with TSC0 for multi-camera synchronization. G335Lg sends metadata in a separate embedded data line.
sh copy_to_target_agx_orin_fg12.sh

# AGX_Orin + G335Lg/G345Lg/G305g/G301g + FG12-16CH: Use the FG12-16CH Dser board with TSC0 for multi-camera synchronization. G335Lg places metadata in the first row of the image.
sh copy_to_target_agx_orin_nomtd_fg12.sh

# AGX_Orin + G335Lg/G345Lg/G305g/G301g + FG96_8CH_GMSL (EVK): Use the FG96_8CH_GMSL_V2 Dser board with PWM01/TSC3 for multi-camera synchronization. With obcam-thin, configure the camera and SerDes in userspace.
sh copy_to_target_agx_orin_fg96_obcam.sh

# AGX_Orin + G335Lg/G345Lg/G305g/G301g + LI-JAG-ADP-GMSL2-8CH: Use the Leopard LI-JAG-ADP-GMSL2-8CH Dser board with TSC0 for multi-camera synchronization. With obcam-thin, configure the camera and SerDes in userspace.
sh copy_to_target_agx_orin_leopard_obcam.sh

# AGX_Orin + G335Lg/G345Lg/G305g/G301g + MIC-FG-8G: if use ADVANTECH MIC-FG-8G Dser board and use TSC1 generate multi-camera synchronization signals.
sh copy_to_target_agx_orin_mic_fg_8g.sh

# AGX_Orin + G335Lg/G345Lg/G305g/G301g + FG96_8CH_GMSL (EVK): If use FG96_8CH_GMSL_V2 Dser board, use TSC1 generate multi-camera synchronization signals and G335Lg place the Metadata data in the first row of the image.
sh copy_to_target_agx_orin_nomtd_fg96.sh

# Orin_NX +  G335Lg/G345Lg/G305g/G301g + FG96_2CH: if use FG96_2CH_V2 Dser board and use pwm1 generate multi-camera synchronization signals.
sh copy_to_target_orin_nx_fg96.sh

# Orin_NX +  G335Lg/G345Lg/G305g/G301g + FG96_2CH: if use FG96_2CH_V2 Dser board and use pwm1 generate multi-camera synchronization signals and G335Lg place the Metadata data in the first row of the image.
sh copy_to_target_orin_nx_nomtd_fg96.sh
```

Reboot the Jetson after the installation completes.

```bash
sudo reboot
```

## Reconnect G300 cameras

Close all camera applications, then run `sh reconnect.sh` from `gmsl-driver-jetson` on the Jetson.
The script uses `fuser` from the `psmisc` package to check for busy devices before reloading the drivers.

## 1 Hz PPS output on AGX Orin with FG96

Run these commands from `gmsl-driver-jetson` after the driver creates `/dev/ob_cam_pps_ctrl`.
On first use, `pps.sh` builds `pps_ctrl_example` automatically using `make` and `gcc`.

| Action | Command |
| --- | --- |
| Enable PPS output | `sh pps.sh start` |
| Check PPS status | `sh pps.sh status` |
| Disable PPS output | `sh pps.sh stop` |
