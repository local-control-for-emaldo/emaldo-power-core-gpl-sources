# Draft email to AIC Semiconductor requesting `LICENSE.aic` coverage for USB firmware

Status: **Draft — not yet sent.** Fill in the sender placeholders below and send
from your own email account.

- **To:** `zhirunliu@aicsemi.com`, `dijiaxu@aicsemi.com`, `chunqiuliu@aicsemi.com`
  (official `@aicsemi.com` sign-offs on the `LICENSE.aic` `linux-firmware` commit `8d279b94`)
- **Subject:** Request: `LICENSE.aic` permission for USB AIC8800D80 firmware binaries (SHA-256 listed)

---

```text
Dear AIC Semiconductor team,

Thank you for publishing LICENSE.aic and submitting AIC8800D80 firmware to
linux-firmware (commit 8d279b943f1f55a9be0dfbe8df7329e4a233791f), and for making
the Linux driver sources available under GPL-2.0.

I am an owner of an Emaldo Power Core home battery (HP5000 board, NXP i.MX6ULL)
that uses your AIC8800D80 module over USB (USB VID:PID a69c:8d81). I am helping an
unofficial community project publish legally redistributable sources for these
devices:

  https://github.com/local-control-for-emaldo/emaldo-power-core-gpl-sources

Emaldo recently provided GPL source for the kernel (5.4.70), U-Boot and the AIC
modules (aic8800_fdrv 6.5.1, aic_load_fw 2.1, aic_btusb 2.2.0), but did not include
the AIC device firmware files loaded from /lib/firmware/aic8800D80/.

We compared the firmware files on the device with the files in linux-firmware
covered by LICENSE.aic, and found that only fw_adid_8800d80_u02.bin is identical
(SHA-256 a526cbd02fcdc495f049f3ad6b5933cb08cd984b16790c716a060d582fee1a56).
The remaining firmware files on the device are the USB builds used by the vendor
USB drivers (fmacfw_8800d80_u02.bin is 349,096 bytes and embeds banner v6.9.1.1,
whereas the linux-firmware file is 332,536 bytes for SDIO). Because LICENSE.aic
applies to unmodified firmware, we understand we cannot redistribute these USB
versions without confirmation from you.

Would you be willing to confirm that these USB AIC8800D80 firmware files may also
be redistributed unchanged in binary form under LICENSE.aic (or under equivalent
terms permitting standalone and image/mirror redistribution unchanged with the
LICENSE.aic notice retained)? A short email confirmation referring to the list
below by SHA-256 would be sufficient for us to document the grant and mirror the
files unchanged with LICENSE.aic included. It would also be very helpful if future
SDK releases could include LICENSE.aic next to these files.

The files on our device are in /lib/firmware/aic8800D80/ with these exact SHA-256s:

  4ede0b9c1a224aca0d37de4968d8b034c07629b2d77eaaa91a4d2103d56879b6  calibmode_8800d80.bin
  abdbd102c6129a8b10fb3c1ea120765c8b6a398500a50f198d7a131ff51bbaf7  fmacfw_8800d80_h_u02.bin
  77b896c79138927c856e171b0b80b2c9317f8c7e1dace6c3aca7e6251c2749ab  fmacfw_8800d80_h_u02_ipc.bin
  2890acfe553cb22b6a6f1b9d0d01d651ff491b0db827e32f26b1741d5b255406  fmacfw_8800d80_u02.bin
  4bbc8454e0b0019f367fedbabbd35962cfee66ba9b159de2a5db1c58c9238f2c  fmacfw_8800d80_u02_ipc.bin
  a526cbd02fcdc495f049f3ad6b5933cb08cd984b16790c716a060d582fee1a56  fw_adid_8800d80_u02.bin
  9cc0dde69252c2f9ed281195a638878991cc54d88c86bbbbed89d64ab9fc7317  fw_ble_scan_ad_filter.bin
  0cd045e94e225d7dfe2e14c0bd5045db76e68b2c7a41278885ca75c1908da4eb  fw_patch_8800d80_u02.bin
  73e86a5d8a4a79463763f35de708102e67125e2a83d2d2a356faab5dcacc786a  fw_patch_8800d80_u02_ext0.bin
  3e3f966e18610f5cb154a47a884c8a805e9307223df3e17a703582778f162337  fw_patch_8800d80_u04.bin
  788422a697a5ae3b9eb4fdca85c40ba20ea7da2bcdc78cd20690aa0c6eb3cda2  fw_patch_table_8800d80_u02.bin
  6d7862576f665aa4a73ae4728ff418870c784fc6e2b965ed0417396fd7d5d9e2  fw_patch_table_8800d80_u04.bin
  b951a07f7e48a356a78049ef4f15fb2f4fe383bf589d7198d8405a2310ca60d8  lmacfw_rf_8800d80_u02.bin

The directory also contains two text configuration files read by the vendor driver
(aic_userconfig_8800d80.txt and aic_powerlimit_8800d80.txt). Please let us know if
those are covered as well:
  56c039d10af63c888b18890f508968a143f034de279fd2c4ec7ee65133e3dbdb  aic_userconfig_8800d80.txt
  00c6e0a326ba67d7dc2fb28079e5f8e53aa2e4abe59603e5fb2b43db503e2324  aic_powerlimit_8800d80.txt

We will not modify any firmware binary, will not reverse engineer, decompile or
disassemble it, and will include LICENSE.aic with every copy and mirror.

If these specific versions are superseded by newer USB AIC8800D80 firmware that AIC
prefers to distribute under LICENSE.aic, we would be equally happy to use those
instead — please just point us to a download location.

Thank you very much for your time and consideration.

Best regards,
[Your full name]
[Your email address / community project contact]
```
