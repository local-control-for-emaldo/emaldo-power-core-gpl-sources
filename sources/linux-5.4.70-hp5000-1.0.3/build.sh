#!/bin/bash
export PATH=$PATH:/usr/local/arm/gcc-linaro-6.5.0-2018.12-x86_64_arm-linux-gnueabihf/bin
make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- LOCALVERSION="" all -j8
cp arch/arm/boot/zImage .
cp arch/arm/boot/dts/hp5000.dtb imx6ul-14x14-evk.dtb
cp .config hp5000_config
echo kernel build finish
