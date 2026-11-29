| Symbol | Meaning      |
|:------:|:------------:|
| ✅     | Working     |
| ⚠️     | Problematic |
| ❌     | Not Working |
| ❔     | Unknown     |

## Supported Devices

<details>
<summary><b><strong>Exynos Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>Exynos 2400/2400e Devices</strong></b></summary>

## Samsung Galaxy S24

<table>
<tr><td>

> [!CAUTION]
> `BIT-9` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-S24.png" width="400" alt="Preview">

**State:** Inactive <br>
**Codename:** e1s

**Contributors:** [Robotix](https://github.com/Robotix22/), [halal-beef](https://github.com/halal-beef/)

### UEFI Status

| Feature            | Description    | State |
|:-------------------|:---------------|:-----:|
| Display            |                | ✅    |
| Internal Storage   |                | ❌    |
| Side Buttons       | Only Volume Up | ⚠️    |
| USB Host Mode      |                | ❌    |
| USB Device Mode    |                | ❌    |
| USB Power Delivery |                | ❌    |
| SD Card            |                | ❌    |
| Windows Boot       |                | ❌    |
| Linux Boot         |                | ❌    |

</details>

<details>
<summary><b><strong>Exynos 9830 Devices</strong></b></summary>

<table>
<tr><td>

> [!IMPORTANT]
> Only 23H2 Windows Builds and Lower are able to Boot.

</td></tr>
</table>

## Samsung Galaxy Note 20 5G

<table>
<tr><td>

> [!CAUTION]
> `BIT-17` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-Note20-5G.png" width="250" alt="Preview">

**State:** Inactive <br>
**Codename:** c1s

**Contributors:** [halal-beef](https://github.com/halal-beef/), [BotchedRPR](https://github.com/BotchedRPR/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ❌    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ❌    |
| USB Power Delivery |             | ❌    |
| SD Card            |             | ❌    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ❌    |

## Samsung Galaxy S20 5G

<table>
<tr><td>

> [!CAUTION]
> `BIT-23` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-S20-5G.png" width="500" alt="Preview">

**State:** Active <br>
**Codename:** x1s

**Contributors:** [halal-beef](https://github.com/halal-beef/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| SD Card            |             | ✅    |
| Windows Boot       | WinPE Only  | ✅    |
| Linux Boot         |             | ❌    |

### OS Status

<table>
<tr><th>Windows</th></tr>
<tr><td>

> [!CAUTION]
> To boot windows on this device, the Platform Hypervisor Extensions partition needs to be erased via `dd if=/dev/zero of=/dev/block/by-name/uh` <br>
> This will stop android from booting until the partition is restored from the BL tar file. <br>
> Erasing this partition is needed since UH traps EL1 MMU Registers, stopping windows from booting.

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ❌    |
| Side Buttons         |               | ❌    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    | 
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ❌    |
| USB Host Mode        |               | ❌    |
| USB Device Mode      |               | ❌    |
| USB Power Delivery   |               | ❌    |
| Charging             |               | ❌    |
| WLAN                 |               | ❌    |
| CPU                  | Only one Core | ⚠️    |
| Touchscreen          |               | ❌    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td></tr>
</table>

## Samsung Galaxy S20 FE

<table>
<tr><td>

> [!CAUTION]
> `BIT-23` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-S20-FE.png" width="432" alt="Preview">

**State:** Inactive <br>
**Codename:** r8s

**Contributors:** [halal-beef](https://github.com/halal-beef/), [Sota4Ever](https://github.com/Sota4Ever/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ❌    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ❌    |
| USB Power Delivery |             | ❌    |
| SD Card            |             | ❌    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ❌    |

</details>

<details>
<summary><b><strong>Exynos 9820 Devices</strong></b></summary>

<table>
<tr><td>

> [!IMPORTANT]
> Only 23H2 Windows Builds and Lower are able to Boot.

</td></tr>
</table>

## Samsung Galaxy S10

<table>
<tr><td>

> [!CAUTION]
> `BIT-16` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-S10.png" width="500" alt="Preview">

**State:** Inactive <br>
**Codename:** beyond1lte

**Contributors:** [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ❌    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ❌    |
| USB Power Delivery |             | ❌    |
| SD Card            |             | ❌    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ❌    |

</details>

<details>
<summary><b><strong>Exynos 9810 Devices</strong></b></summary>

<table>
<tr><td>

> [!IMPORTANT]
> Only 23H2 Windows Builds and Lower are able to Boot.

</td></tr>
</table>

## Samsung Galaxy S9

<table>
<tr><td>

> [!CAUTION]
> `BIT-17` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-S9.png" width="500" alt="Preview">

**State:** Active <br>
**Codename:** starlte

**Contributors:** [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ❌    |
| USB Power Delivery |             | ❌    |
| SD Card            |             | ❌    |
| Windows Boot       |             | ✅    |
| Linux Boot         |             | ❌    |

### OS Status

<table>
<tr><th>Windows</th></tr>
<tr><td>

> [!IMPORTANT]
> Only Windows PE boots.

| Feature              | Description  | State |
|:---------------------|:-------------|:-----:|
| Internal Storage     |              | ❌    |
| Side Buttons         |              | ❌    |
| Proximity Sensor     |              | ❌    |
| Light Sensor         |              | ❌    |
| Accelerometer Sensor |              | ❌    |
| Compass Sensor       |              | ❌    | 
| Gyroscope Sensor     |              | ❌    |
| Fingerprint Sensor   |              | ❌    |
| NFC Sensor           |              | ❌    |
| Temperature Sensor   |              | ❌    |
| Battery              |              | ❌    |
| USB Host Mode        |              | ❌    |
| USB Device Mode      |              | ❌    |
| USB Power Delivery   |              | ❌    |
| Charging             |              | ❌    |
| WLAN                 |              | ❌    |
| CPU                  | Only 4 Cores | ⚠️    |
| Touchscreen          |              | ❌    |
| Bluetooth            |              | ❌    |
| GPS                  |              | ❌    |
| Speakers             |              | ❌    |
| Microphone           |              | ❌    |
| GPU                  |              | ❌    |
| Camera               |              | ❌    |
| Mobile Data          |              | ❌    |
| Display              |              | ✅    | 
| Vibration            |              | ❌    |

</td></tr>
</table>

</details>

<details>
<summary><b><strong>Exynos 8895 Devices</strong></b></summary>

<table>
<tr><td>

> [!IMPORTANT]
> Only 23H2 Windows Builds and Lower are able to Boot.

</td></tr>
</table>

## Samsung Galaxy S8

<table>
<tr><td>

> [!CAUTION]
> `BIT-5` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-S8.png" width="630" alt="Preview">

**State:** Inactive <br>
**Codename:** dreamlte

**Contributors:** [kdetechy-mp4](https://github.com/kdetechy-mp4/), [Robotix](https://github.com/Robotix22/), [halal-beef](https://github.com/halal-beef/),

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ❌    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ❌    |
| USB Power Delivery |             | ❌    |
| SD Card            |             | ❌    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ❌    |

</details>

<details>
<summary><b><strong>Exynos 7885 Devices</strong></b></summary>

<table>
<tr><td>

> [!IMPORTANT]
> Only 23H2 Windows Builds and Lower are able to Boot.

</td></tr>
</table>

## Samsung Galaxy Tab A 10.1 (2019, 4G)

<table>
<tr><td>

> [!CAUTION]
> `BIT-8` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-A-10-1-2019.png" width="500" alt="Preview">

**State:** Active <br>
**Codename:** gta3xllte

**Contributors:** [halal-beef](https://github.com/halal-beef/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| SD Card            |             | ✅    |
| Windows Boot       |             | ✅    |
| Linux Boot         |             | ❌    |

<table>
<tr><th>Windows</th>
</tr>
<tr><td>

> [!IMPORTANT]
> Only Windows PE boots.

| Feature              | Description  | State |
|:---------------------|:-------------|:-----:|
| Internal Storage     |              | ❌    |
| Side Buttons         |              | ❌    |
| Proximity Sensor     |              | ❌    |
| Light Sensor         |              | ❌    |
| Accelerometer Sensor |              | ❌    |
| Compass Sensor       |              | ❌    | 
| Gyroscope Sensor     |              | ❌    |
| Fingerprint Sensor   |              | ❌    |
| NFC Sensor           |              | ❌    |
| Temperature Sensor   |              | ❌    |
| Battery              |              | ❌    |
| USB Host Mode        |              | ❌    |
| USB Device Mode      |              | ❌    |
| USB Power Delivery   |              | ❌    |
| Charging             |              | ❌    |
| WLAN                 |              | ❌    |
| CPU                  | Only 1 Core  | ⚠️    |
| Touchscreen          |              | ❌    |
| Bluetooth            |              | ❌    |
| GPS                  |              | ❌    |
| Speakers             |              | ❌    |
| Microphone           |              | ❌    |
| GPU                  |              | ❌    |
| Camera               |              | ❌    |
| Mobile Data          |              | ❌    |
| Display              |              | ✅    | 
| Vibration            |              | ❌    |

</td></tr>
</table>

## Samsung Galaxy A10

<table>
<tr><td>

> [!CAUTION]
> `BIT-9` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-A10.png" width="500" alt="Preview">

**State:** Inactive <br>
**Codename:** a10

**Contributors:** [snaccy](https://github.com/sonic011gamer/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| SD Card            |             | ❌    |
| Windows Boot       |             | ✅    |
| Linux Boot         |             | ❌    |

<table>
<tr><th>Windows</th>
</tr>
<tr><td>

> [!IMPORTANT]
> Only Windows PE boots.

| Feature              | Description  | State |
|:---------------------|:-------------|:-----:|
| Internal Storage     |              | ❌    |
| Side Buttons         |              | ❌    |
| Proximity Sensor     |              | ❌    |
| Light Sensor         |              | ❌    |
| Accelerometer Sensor |              | ❌    |
| Compass Sensor       |              | ❌    | 
| Gyroscope Sensor     |              | ❌    |
| Fingerprint Sensor   |              | ❌    |
| NFC Sensor           |              | ❌    |
| Temperature Sensor   |              | ❌    |
| Battery              |              | ❌    |
| USB Host Mode        |              | ❌    |
| USB Device Mode      |              | ❌    |
| USB Power Delivery   |              | ❌    |
| Charging             |              | ❌    |
| WLAN                 |              | ❌    |
| CPU                  | Only 1 Core  | ⚠️    |
| Touchscreen          |              | ❌    |
| Bluetooth            |              | ❌    |
| GPS                  |              | ❌    |
| Speakers             |              | ❌    |
| Microphone           |              | ❌    |
| GPU                  |              | ❌    |
| Camera               |              | ❌    |
| Mobile Data          |              | ❌    |
| Display              |              | ✅    | 
| Vibration            |              | ❌    |

</td></tr>
</table>

## Samsung Galaxy A7 (2018)

<table>
<tr><td>

> [!CAUTION]
> `BIT-5` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-A7.png" width="500" alt="Preview">

**State:** Inactive <br>
**Codename:** a7

**Contributors:** [Icesito](https://github.com/Icesito68/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ❌    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ❌    |
| USB Power Delivery |             | ❌    |
| SD Card            |             | ❌    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ❌    |

</details>

<details>
<summary><b><strong>Exynos 7870 Devices</strong></b></summary>

<table>
<tr><td>

> [!IMPORTANT]
> Only 23H2 Windows Builds and Lower are able to Boot.

</td></tr>
</table>

## Samsung Galaxy Tab A 10.1 (2016)

<table>
<tr><td>

> [!CAUTION]
> `BIT-7` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-Tab-A-10.1.png" width="500" alt="Preview">

**State:** Inactive <br>
**Codename:** gtaxllte

**Contributors:** [Glitchythedev](https://github.com/Glitchythedev/), [AistopGit](https://github.com/AistopGit)

### UEFI Status

| Feature            | Description           | State |
|:-------------------|:----------------------|:-----:|
| Display            |                       | ✅    |
| Internal Storage   |                       | ✅    |
| Side Buttons       |                       | ✅    |
| USB Host Mode      |                       | ❌    |
| USB Device Mode    |                       | ❌    |
| USB Power Delivery |                       | ❌    |
| SD Card            |                       | ❌    |
| Windows Boot       |                       | ✅    |
| Linux Boot         |                       | ❌    |

### OS Status

<table>
<tr><th>Windows</th></tr>
<tr><td>

> [!IMPORTANT]
> Needs [Windows Drivers](https://github.com/AistopGit/windows_oem_samsung_gtaxllte).

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ✅    |
| Side Buttons         |               | ❌    |
| Proximity Sensor     |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    |
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ❌    |
| USB                  |               | ❌    |
| Charging             |               | ❌    |
| WLAN                 |               | ❌    |
| CPU                  | One Core only | ⚠️    |
| Touchscreen          |               | ❌    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Flashlight           |               | ❌    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    |
| Vibration            |               | ❌    |

</td></tr>
</table>

</details>

</details>

---

<details>
<summary><b><strong>MediaTek Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>MediaTek G99 Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>Xiaomi Devices</strong></b></summary>

## Xiaomi POCO M5

<img align="right" src="Resources/Pictures/Xiaomi-POCO-M5.png" width="400" alt="Preview">

**State:** Inactive <br>
**Codename:** stone

**Contributors:** [Nikroks](https://github.com/N1kroks/)

### UEFI Status

| Feature            | Description    | State |
|:-------------------|:---------------|:-----:|
| Display            |                | ✅    |
| Internal Storage   |                | ❌    |
| Side Buttons       |                | ✅    |
| USB Host Mode      |                | ❌    |
| USB Device Mode    |                | ❌    |
| USB Power Delivery |                | ❌    |
| SD Card            |                | ❌    |
| Windows Boot       |                | ❌    |
| Linux Boot         |                | ❌    |

</details>

---

</details>

<details>
<summary><b><strong>MediaTek P65/G80 Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>Xiaomi Devices</strong></b></summary>

## Xiaomi Redmi 9

<img align="right" src="Resources/Pictures/Xiaomi-Redmi-9.png" width="500" alt="Preview">

**State:** Inactive <br>
**Codename:** lancelot

**Contributors:** [Nikroks](https://github.com/N1kroks/)

### UEFI Status

| Feature            | Description    | State |
|:-------------------|:---------------|:-----:|
| Display            |                | ✅    |
| Internal Storage   |                | ✅    |
| Side Buttons       |                | ✅    |
| USB Host Mode      |                | ❌    |
| USB Device Mode    |                | ❌    |
| USB Power Delivery |                | ❌    |
| SD Card            |                | ✅    |
| Windows Boot       |                | ✅    |
| Linux Boot         |                | ❌    |


### OS Status

<table>
<tr><th>Windows</th></tr>
<tr><td>

> [!IMPORTANT]
> Only Windows PE boots.

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ❌    |
| Side Buttons         |               | ❌    |
| Proximity Sensor     |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    |
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ❌    |
| USB                  |               | ❌    |
| Charging             |               | ❌    |
| WLAN                 |               | ❌    |
| CPU                  | One Core only | ⚠️    |
| Touchscreen          |               | ❌    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Flashlight           |               | ❌    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    |
| Vibration            |               | ❌    |

</td></tr>
</table>

</details>

</details>

<details>
<summary><b><strong>MediaTek MT6735/MT8735 Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>Lenovo Devices</strong></b></summary>

## Lenovo TAB 2 A8-50LC

<img align="right" src="Resources/Pictures/Lenovo-TAB-2-A8-50LC.png" width="400" alt="Preview">

**State:** Inactive <br>
**Codename:** a850lc

**Contributors:** [NORTCHOT](https://github.com/NORTCHOT/)

### UEFI Status

| Feature            | Description    | State |
|:-------------------|:---------------|:-----:|
| Display            |                | ✅    |
| Internal Storage   |                | ❌    |
| Side Buttons       |                | ✅    |
| USB Host Mode      |                | ❌    |
| USB Device Mode    |                | ❌    |
| USB Power Delivery |                | ❌    |
| SD Card            |                | ❌    |
| Windows Boot       | No ACPI Tables | ❌    |
| Linux Boot         |                | ❔    |

</details>

</details>

</details>

---

<details>
<summary><b><strong>Snapdragon Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>Snapdragon 8 Elite Gen 5 Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>OnePlus Devices</strong></b></summary>

## OnePlus 15

<img align="right" src="Resources/Pictures/OnePlus-15.png" width="400" alt="Preview">

**State:** Active <br>
**Codename:** infiniti

**Contributors:** [Robotix](https://github.com/Robotix22/), [FantomTchi7](https://github.com/FantomTchi7)

### UEFI Status

| Feature            | Description  | State |
|:-------------------|:-------------|:-----:|
| Display            |              | ✅    |
| Internal Storage   |              | ✅    |
| Side Buttons       |              | ✅    |
| USB Host Mode      |              | ❌    |
| USB Device Mode    |              | ✅    |
| USB Power Delivery |              | ❌    |
| Mass Storage       |              | ✅    |
| Windows Boot       |              | ❌    |
| Linux Boot         |              | ✅    |

<table>
<tr><th>Linux</th></tr>
<tr><td>

> [!IMPORTANT]
> Linux Requires: [Mainline Kernel](https://github.com/FantomTchi7/kaanapali-mainline-linux).

> [!NOTE]
> The PostmarketOS Site for this Device can be Found [here](https://wiki.postmarketos.org/wiki/OnePlus_15_(oneplus-infiniti)).

| Feature              | Description      | State |
|:---------------------|:-----------------|:-----:|
| Internal Storage     |                  | ✅    |
| Side Buttons         |                  | ❔    |
| Proximity Sensor     |                  | ❌    |
| Light Sensor         |                  | ❌    |
| Accelerometer Sensor |                  | ❌    |
| Compass Sensor       |                  | ❌    | 
| Gyroscope Sensor     |                  | ❌    |
| Fingerprint Sensor   |                  | ❌    |
| NFC Sensor           |                  | ❌    |
| Temperature Sensor   |                  | ❌    |
| Battery              |                  | ❔    |
| USB Host Mode        |                  | ❌    |
| USB Device Mode      |                  | ✅    |
| USB Power Delivery   |                  | ❌    |
| Charging             |                  | ❔    |
| WLAN                 |                  | ❌    |
| CPU                  |                  | ✅    |
| Touchscreen          |                  | ❌    |
| Bluetooth            |                  | ❌    |
| GPS                  |                  | ❌    |
| Speakers             |                  | ❌    |
| Microphone           |                  | ❌    |
| GPU                  |                  | ❌    |
| Camera               |                  | ❌    |
| Flashlight           |                  | ❌    |
| Mobile Data          |                  | ❌    |
| Display              | Only framebuffer | ⚠️    | 
| Vibration            |                  | ❌    |

</td></tr>
</table>

</details>

---

</details>

<details>
<summary><b><strong>Snapdragon 8 Gen 5 Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>OnePlus Devices</strong></b></summary>

## OnePlus 15R

<img align="right" src="Resources/Pictures/OnePlus-15R.png" width="400" alt="Preview">

**State:** Active <br>
**Codename:** macan

**Contributors:** [Robotix](https://github.com/Robotix22/), [Nikka](https://github.com/NikkaGames)

### UEFI Status

| Feature            | Description  | State |
|:-------------------|:-------------|:-----:|
| Display            |              | ✅    |
| Internal Storage   |              | ✅    |
| Side Buttons       |              | ✅    |
| USB Host Mode      |              | ❌    |
| USB Device Mode    |              | ✅    |
| USB Power Delivery |              | ❌    |
| Mass Storage       |              | ✅    |
| Windows Boot       |              | ❌    |
| Linux Boot         |              | ❌    |

</details>

---

</details>

<details>
<summary><b><strong>Snapdragon 8 Elite Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>OnePlus Devices</strong></b></summary>

## OnePlus 13

<img align="right" src="Resources/Pictures/OnePlus-13.png" width="550" alt="Preview">

**State:** Inactive <br>
**Codename:** dodge

**Contributors:** [Robotix](https://github.com/Robotix22/), [N1kroks](https://github.com/N1kroks/), [index986](https://github.com/index986/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:-------------|:-----:|
| Display            |              | ✅    |
| Internal Storage   |              | ✅    |
| Side Buttons       |              | ✅    |
| USB Host Mode      |              | ❌    |
| USB Device Mode    |              | ✅    |
| USB Power Delivery |              | ❌    |
| Mass Storage       |              | ✅    |
| Windows Boot       |              | ❌    |
| Linux Boot         |              | ✅    |

<table>
<tr><th>Linux</th></tr>
<tr><td>

> [!IMPORTANT]
> Linux Requires: [Mainline Kernel](https://github.com/index986/sm8750-mainline).

> [!NOTE]
> The PostmarketOS Site for this Device can be Found [here](https://wiki.postmarketos.org/wiki/OnePlus_13_(oneplus-dodge)).

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ✅    |
| Side Buttons         |               | ✅    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    | 
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ❌    |
| USB Host Mode        |               | ❌    |
| USB Device Mode      |               | ✅    |
| USB Power Delivery   |               | ❌    |
| Charging             | No indication | ⚠️    |
| WLAN                 |               | ❌    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ✅    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Camera               |               | ❌    |
| Flashlight           |               | ✅    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td></tr>
</table>

## OnePlus 13s

<table>
<tr><td>

> [!CAUTION]
> ARB Version 1 is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/OnePlus-13s.png" width="550" alt="Preview">

**State:** Active <br>
**Codename:** pagani

**Contributors:** [renhiyama](https://github.com/renhiyama/), [Robotix](https://github.com/Robotix22/), [N1kroks](https://github.com/N1kroks/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:-------------|:-----:|
| Display            |              | ✅    |
| Internal Storage   |              | ✅    |
| Side Buttons       |              | ✅    |
| USB Host Mode      |              | ❌    |
| USB Device Mode    |              | ✅    |
| USB Power Delivery |              | ❌    |
| Mass Storage       |              | ✅    |
| Windows Boot       |              | ❌    |
| Linux Boot         |              | ❌    |

<table>
<tr><th>Linux</th></tr>
<tr><td>

> [!NOTE]
> Work in Progress can be found [here](https://github.com/renhiyama/pagani-kernel).

</td></tr>
</table>
</details>

<details>
<summary><b><strong>Xiaomi Devices</strong></b></summary>

## Xiaomi Redmi K90

<img align="right" src="Resources/Pictures/Xiaomi-Redmi-K90.png" width="500" alt="Preview">

**State:** Active <br>
**Codename:** annibale

**Contributors:** [wljf817](https://github.com/wljf817/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| Mass Storage       |             | ✅    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ❌    |

</details>

---

</details>

<details>
<summary><b><strong>Snapdragon 8s Gen 4 Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>Xiaomi Devices</strong></b></summary>

## Xiaomi Poco F7

<img align="right" src="Resources/Pictures/Xiaomi-Poco-F7.png" width="400" alt="Preview">

**State:** Inactive <br>
**Codename:** onyx

**Contributors:** [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description              | State |
|:-------------------|:-------------------------|:-----:|
| Display            |                          | ✅    |
| Internal Storage   |                          | ✅    |
| Side Buttons       |                          | ✅    |
| USB Host Mode      |                          | ❌    |
| USB Device Mode    |                          | ✅    |
| USB Power Delivery |                          | ❌    |
| Mass Storage       |                          | ✅    |
| Windows Boot       |                          | ❌    |
| Linux Boot         |                          | ❌    |

</details>

---

</details>

<details>
<summary><b><strong>Snapdragon 8 Gen 3 Devices</strong></b></summary>

<br>

<table>
<tr><td>

> [!IMPORTANT]
> Only Windows Builds 26090 or higher Work.

</td></tr>
</table>

<details>
<summary><b><strong>OnePlus Devices</strong></b></summary>

## OnePlus 13R / Ace 5

<img align="right" src="Resources/Pictures/OnePlus-13R.png" width="400" alt="Preview">

**State:** Active <br>
**Codename:** giulia <br>
**Models:** 2

**Contributors:** [Robotix](https://github.com/Robotix22/), [olegos2](https://github.com/olegos2/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| Mass Storage       |             | ✅    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ❌    |

</details>

---

</details>

<details>
<summary><b><strong>Snapdragon 8s Gen 3 / 7+ Gen 3 Devices</strong></b></summary>

<br>

<table>
<tr><td>

> [!IMPORTANT]
> Only Windows Builds 26090 or higher Work.

</td></tr>
</table>

<details>
<summary><b><strong>Realme Devices</strong></b></summary>

## Realme GT Neo6

<img align="right" src="Resources/Pictures/Realme-GT-Neo6.png" width="400" alt="Preview">

**State:** Inactive <br>
**Codename:** bale_b

**Contributors:** [Robotix](https://github.com/Robotix22/), [Shandorman](https://github.com/jiganomegsdfdf/), [InternalHellhound](https://github.com/InternalHellhound), [index986](https://github.com/index986/), [Daniel224455](https://github.com/Daniel224455/), [Aistop](https://github.com/AistopGit/)

### UEFI Status

| Feature            | Description              | State |
|:-------------------|:-------------------------|:-----:|
| Display            |                          | ✅    |
| Internal Storage   |                          | ✅    |
| Side Buttons       |                          | ✅    |
| USB Host Mode      |                          | ❌    |
| USB Device Mode    |                          | ✅    |
| USB Power Delivery |                          | ❌    |
| Mass Storage       |                          | ✅    |
| Windows Boot       |                          | ✅    |
| Linux Boot         |                          | ❌    |

### OS Status

<table>
<tr><th>Windows</th></tr>
<tr><td>

> [!IMPORTANT]
> Only Windows PE boots.

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ❌    |
| Side Buttons         |               | ❌    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    | 
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ❌    |
| USB Host Mode        |               | ❌    |
| USB Device Mode      |               | ❌    |
| USB Power Delivery   |               | ❌    |
| Charging             |               | ❌    |
| WLAN                 |               | ❌    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ❌    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td></tr>
</table>

</details>

<details>
<summary><b><strong>Xiaomi Devices</strong></b></summary>

## Xiaomi Pad 7 Pro

<img align="right" src="Resources/Pictures/Xiaomi-Pad-7-Pro.png" width="400" alt="Preview">

**State:** Inactive <br>
**Codename:** muyu

**Contributors:** [Sinetek (mail)](mailto:philmb3487@proton.me), [Sinetek (gitlab)](https://gitlab.com/philmb3487/)

### UEFI Status

| Feature            | Description  | State |
|:-------------------|:-------------|:-----:|
| Display            |              | ✅    |
| Internal Storage   |              | ✅    |
| Side Buttons       |              | ✅    |
| USB Host Mode      |              | ❌    |
| USB Device Mode    |              | ✅    |
| USB Power Delivery |              | ❌    |
| Mass Storage       |              | ✅    |
| Windows Boot       |              | ❌    |
| Linux Boot         |              | ❌    |

## Xiaomi Poco F6

<img align="right" src="Resources/Pictures/Xiaomi-Poco-F6.png" width="400" alt="Preview">

**State:** Inactive <br>
**Codename:** peridot

**Contributors:** [Robotix](https://github.com/Robotix22/), [PugzAreCute](https://github.com/PugzAreCute), [InternalHellhound](https://github.com/InternalHellhound), [iNUCi](https://github.com/iNUCi), [Daniel224455](https://github.com/Daniel224455/), [Aistop](https://github.com/AistopGit/)

### UEFI Status

| Feature            | Description  | State |
|:-------------------|:-------------|:-----:|
| Display            |              | ✅    |
| Internal Storage   |              | ✅    |
| Side Buttons       |              | ✅    |
| USB Host Mode      |              | ❌    |
| USB Device Mode    |              | ✅    |
| USB Power Delivery |              | ❌    |
| Mass Storage       |              | ✅    |
| Windows Boot       |              | ✅    |
| Linux Boot         |              | ❌    |

### OS Status

<table>
<tr><th>Windows</th>
</tr>
<tr><td>

> [!IMPORTANT]
> Only Windows PE boots.

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ❌    |
| Side Buttons         |               | ❌    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    | 
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ❌    |
| USB Host Mode        |               | ❌    |
| USB Device Mode      |               | ❌    |
| USB Power Delivery   |               | ❌    |
| Charging             |               | ❌    |
| WLAN                 |               | ❌    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ❌    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td></tr>
</table>

</details>

---

</details>

<details>
<summary><b><strong>Snapdragon 8 Gen 2 Devices</strong></b></summary>

<br>

<table>
<tr><td>

> [!IMPORTANT]
> Only Windows Builds 26090 or higher Work.

</td></tr>
</table>

<details>
<summary><b><strong>Samsung Devices</strong></b></summary>

## Samsung Galaxy Flip5

<table>
<tr><td>

> [!CAUTION]
> `BIT-5` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-Flip5.png" width="400" alt="Preview">

**State:** Active <br>
**Codename:** b5q

**Contributors:** [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description                 | State |
|:-------------------|:----------------------------|:-----:|
| Display            |                             | ✅    |
| Cover Display      | No Driver to Handle it      | ⚠️    |
| Internal Storage   |                             | ✅    |
| Side Buttons       |                             | ✅    |
| USB Host Mode      |                             | ❌    |
| USB Device Mode    |                             | ✅    |
| USB Power Delivery |                             | ❌    |
| Mass Storage       |                             | ✅    |
| Windows Boot       |                             | ❌    |
| Linux Boot         |                             | ❌    |

### OS Status

<table>
<tr><th>Windows</th></tr>
<tr><td>

| Feature              | Description                                                                                                       | State |
|:---------------------|:------------------------------------------------------------------------------------------------------------------|:-----:|
| Internal Storage     | Needs [Special Setup](https://github.com/Project-Silicium/Guides/blob/main/Vendors/Samsung/Modding-UFS/README.md) | ✅    |
| Side Buttons         |                                                                                                                   | ❌    |
| Proximity Sensor     |                                                                                                                   | ❌    |
| Light Sensor         |                                                                                                                   | ❌    |
| Accelerometer Sensor |                                                                                                                   | ❌    |
| Compass Sensor       |                                                                                                                   | ❌    |
| Gyroscope Sensor     |                                                                                                                   | ❌    |
| Fingerprint Sensor   |                                                                                                                   | ❌    |
| Barometer Sensor     |                                                                                                                   | ❌    |
| Geomagnetic Sensor   |                                                                                                                   | ❌    |
| Hall Sensor          |                                                                                                                   | ❌    |
| Temperature Sensor   |                                                                                                                   | ❌    |
| Battery              |                                                                                                                   | ❌    |
| USB Host Mode        |                                                                                                                   | ❌    |
| USB Device Mode      |                                                                                                                   | ❌    |
| USB Power Delivery   |                                                                                                                   | ❌    |
| Charging             |                                                                                                                   | ❌    |
| WLAN                 |                                                                                                                   | ❌    |
| CPU                  |                                                                                                                   | ✅    |
| Touchscreen          |                                                                                                                   | ❌    |
| Bluetooth            |                                                                                                                   | ❌    |
| GPS                  |                                                                                                                   | ❌    |
| Speakers             |                                                                                                                   | ❌    |
| Microphone           |                                                                                                                   | ❌    |
| GPU                  |                                                                                                                   | ❌    |
| Camera               |                                                                                                                   | ❌    |
| Mobile Data          |                                                                                                                   | ❌    |
| Display              |                                                                                                                   | ✅    |
| Vibration            |                                                                                                                   | ❌    |

</td></tr>
</table>

## Samsung Galaxy S23+

<table>
<tr><td>

> [!CAUTION]
> `BIT-8` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-S23+.png" width="400" alt="Preview">

**State:** Active <br>
**Codename:** dm2q

**Contributors:** [Violet](https://github.com/ghatt-o/), [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description                 | State |
|:-------------------|:----------------------------|:-----:|
| Display            |                             | ✅    |
| Internal Storage   |                             | ✅    |
| Side Buttons       | No power button             | ⚠️    |
| USB Host Mode      |                             | ❌    |
| USB Device Mode    |                             | ❔    |
| USB Power Delivery |                             | ❌    |
| Mass Storage       |                             | ❔    |
| Windows Boot       |                             | ❌    |
| Linux Boot         |                             | ✅    |

### OS Status

<table>
<tr><th>Linux</th></tr>
<tr><td>

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ✅    |
| Side Buttons         |               | ✅    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    | 
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ❌    |
| USB Host Mode        |               | ❔    |
| USB Device Mode      |               | ✅    |
| USB Power Delivery   |               | ❔    |
| Charging             | Slow Charging | ✅    |
| WLAN                 |               | ❌    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ❌    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ✅    |
| Camera               |               | ❌    |
| Flashlight           |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td></tr>
</table>

## Samsung Galaxy Tab S9 (Wi-Fi)

<img align="right" src="Resources/Pictures/Samsung-Galaxy-Tab-S9-Wi-Fi.png" width="330" alt="Preview">

**State:** Active <br>
**Codename:** gts9wifi

**Contributors:** [nacht20-de](https://github.com/nacht20-de)

### UEFI Status

| Feature            | Description                                          | State |
|:-------------------|:-----------------------------------------------------|:-----:|
| Display            |                                                      | ✅    |
| Internal Storage   |                                                      | ✅    |
| Side Buttons       |                                                      | ✅    |
| USB Host Mode      |                                                      | ❌    |
| USB Device Mode    |                                                      | ✅    |
| USB Power Delivery |                                                      | ❌    |
| Mass Storage       |                                                      | ✅    |
| SD Card            |                                                      | ❔    |
| Windows Boot       |                                                      | ❌    |
| Linux Boot         |                                                      | ❌    |

</details>

<details>
<summary><b><strong>OnePlus Devices</strong></b></summary>

## OnePlus 12R / Ace 3

<img align="right" src="Resources/Pictures/OnePlus-12R.png" width="350" alt="Preview">

**State:** Inactive <br>
**Codename:** aston <br>
**Models:** 2

**Contributors:** [Robotix](https://github.com/Robotix22/), [Shandorman](https://github.com/jiganomegsdfdf/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| Mass Storage       |             | ✅    |
| Windows Boot       |             | ✅    |
| Linux Boot         |             | ✅    |

### OS Status

<table>
<tr><th>Windows</th><th>Linux</th></tr>
<tr><td>

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ✅    |
| Side Buttons         |               | ❌    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Gyroscope Sensor     |               | ❌    |
| Magnetometer Sensor  |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   | Only Battery  | ⚠️    |
| Battery              |               | ✅    |
| USB Host Mode        |               | ❌    |
| USB Device Mode      |               | ❔    |
| USB Power Delivery   |               | ❌    |
| Charging             | No Indication | ⚠️    |
| WLAN                 |               | ❌    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ❌    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td>
<td>

> [!IMPORTANT]
> Linux Requires: [Mainline Kernel](https://github.com/jiganomegsdfdf/aston-mainline).

> [!TIP]
> Recommended Guide: [Ubuntu](https://github.com/jiganomegsdfdf/ubuntu-oneplus-aston).

| Feature              | Description             | State |
|:---------------------|:------------------------|:-----:|
| Internal Storage     |                         | ✅    |
| Side Buttons         |                         | ✅    |
| Proximity Sensor     |                         | ❌    |
| Light Sensor         |                         | ✅    |
| Accelerometer Sensor |                         | ❌    |
| Gyroscope Sensor     |                         | ❌    |
| Magnetometer Sensor  | Userspace Issues        | ⚠️    |
| Fingerprint Sensor   |                         | ❌    |
| NFC Sensor           | Untested                | ❔    |
| Temperature Sensor   |                         | ✅    |
| Battery              |                         | ✅    |
| USB Host Mode        |                         | ❌    |
| USB Device Mode      |                         | ✅    |
| USB Power Delivery   |                         | ❌    |
| Charging             | 100W = 1.1W             | ⚠️    |
| WLAN                 |                         | ✅    |
| CPU                  |                         | ✅    |
| Touchscreen          |                         | ✅    |
| Bluetooth            |                         | ✅    |
| GPS                  |                         | ❌    |
| Speakers             |                         | ✅    |
| Microphone           |                         | ✅    |
| GPU                  |                         | ✅    |
| Camera               | Only Front, Macroand UW | ✅    |
| Mobile Data          |                         | ❌    |
| Display              |                         | ✅    | 
| Vibration            |                         | ❌    |

</td></tr>
</table>

## OnePlus 11 5G

<img align="right" src="Resources/Pictures/OnePlus-11.png" width="350" alt="Preview">

**State:** Inactive <br>
**Codename:** salami <br>

**Contributors:** [Degdag](https://github.com/degdag/), [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| Mass Storage       |             | ✅    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ❌    |

</td></tr>
</table>

</details>

<details>

<summary><b><strong>Qualcomm Devices</strong></b></summary>

## Qualcomm Technologies, Inc. QRD8550

**State:** Active <br>
**Codename:** qrd8550 <br>

**Contributors:** [arminask](https://github.com/arminask/), [map220v](https://github.com/map220v/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| Mass Storage       |             | ✅    |
| Windows Boot       |             | ✅    |
| Linux Boot         |             | ❌    |

### OS Status

<table>
<tr><th>Windows</th>
<tr><td>

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ✅    |
| Side Buttons         |               | ✅    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Gyroscope Sensor     |               | ❌    |
| Magnetometer Sensor  |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   |               | ✅    |
| Battery              |               | ✅    |
| USB Host Mode        |               | ❔    |
| USB Device Mode      |               | ❔    |
| USB Power Delivery   |               | ❔    |
| Charging             |               | ✅    |
| WLAN                 |               | ❌    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ✅    |
| Bluetooth            |               | ✅    |
| GPS                  |               | ✅    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td></tr>
</table>

</details>

<details>
<summary><b><strong>Xiaomi Devices</strong></b></summary>

## Xiaomi 13 Pro

<img align="right" src="Resources/Pictures/Xiaomi-13-Pro.png" width="350" alt="Preview">

**State:** Active <br>
**Codename:** nuwa

**Contributors:** [Alfa](https://github.com/alfaonyt/), [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| Mass Storage       |             | ✅    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ✅    |

### OS Status

<table>
<tr><th>Linux</th></tr>
<tr><td>

> [!IMPORTANT]
> Linux Requires: [Mainline Kernel](https://github.com/alfaonyt/nuwa-mainline).

| Feature              | Description             | State |
|:---------------------|:------------------------|:-----:|
| Internal Storage     | No UFS Deep Sleep       | ✅    |
| Side Buttons         |                         | ✅    |
| Proximity Sensor     |                         | ❌    |
| Light Sensor         |                         | ❌    |
| Accelerometer Sensor |                         | ✅    |
| Gyroscope Sensor     |                         | ✅    |
| Magnetometer Sensor  |                         | ❌    |
| Fingerprint Sensor   |                         | ❌    |
| NFC Sensor           | Expected to work; untested | ❔ |
| Temperature Sensor   |                         | ❌    |
| Battery              |                         | ✅    |
| USB Host Mode        |                         | ✅    |
| USB Device Mode      |                         | ✅    |
| USB Power Delivery   |                         | ✅    |
| Charging             |                         | ✅    |
| WLAN                 |                         | ✅    |
| CPU                  |                         | ✅    |
| Touchscreen          |                         | ✅    |
| Bluetooth            |                         | ✅    |
| GPS                  |                         | ❌    |
| Speakers             |                         | ✅    |
| Microphone           |                         | ❌    |
| GPU                  |                         | ✅    |
| Camera               | Ultrawide reported working but reversed; untested | ⚠️ |
| Mobile Data          | SIM and networks detected; not fully tested | ⚠️ |
| Display              |                         | ✅    | 
| Vibration            |                         | ✅    |
| IR Blaster           |                         | ✅    |

</td></tr>
</table>

</details>

<details>
<summary><b><strong>ZTE Devices</strong></b></summary>

## ZTE Nubia RedMagic 8 Pro

<img align="right" src="Resources/Pictures/RedMagic-8-Pro.png" width="350" alt="Preview">

**State:** Inactive <br>
**Codename:** nx729j

**Contributors:** [Robotix](https://github.com/Robotix22/), [Nikka](https://github.com/NikkaGames/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| Mass Storage       |             | ✅    |
| Windows Boot       |             | ✅    |
| Linux Boot         |             | ❌    |

### OS Status

<table>
<tr><th>Windows</th></tr>
<tr><td>

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ✅    |
| Side Buttons         |               | ❌    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Gyroscope Sensor     |               | ❌    |
| Magnetometer Sensor  |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ❌    |
| USB Host Mode        |               | ❌    |
| USB Device Mode      |               | ❔    |
| USB Power Delivery   |               | ❌    |
| Charging             |               | ❌    |
| WLAN                 |               | ❌    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ❌    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td>
</tr>
</table>

</details>

---

</details>

<details>
<summary><b><strong>Snapdragon 8+ Gen 1 / 7+ Gen 2 Devices</strong></b></summary>

<br>

<table>
<tr><td>

> [!IMPORTANT]
> Only Windows Builds 26090 or higher Work.

</td></tr>
</table>

<details>
<summary><b><strong>Nothing Devices</strong></b></summary>

## Nothing Phone (2)

<img align="right" src="Resources/Pictures/Nothing-Phone-2.png" width="500" alt="Preview">

**State:** Inactive <br>
**Codename:** pong

**Contributors:** [Robotix](https://github.com/Robotix22/), [N1kroks](https://github.com/N1kroks/), [index986](https://github.com/index986/)

### UEFI Status

| Feature            | Description       | State |
|:-------------------|:------------------|:-----:|
| Display            |                   | ✅    |
| Internal Storage   |                   | ✅    |
| Side Buttons       |                   | ✅    |
| USB Host Mode      |                   | ❌    |
| USB Device Mode    |                   | ✅    |
| USB Power Delivery |                   | ❌    |
| Mass Storage       |                   | ✅    |
| Windows Boot       |                   | ✅    |
| Linux Boot         |                   | ✅    |

### OS Status

<table>
<tr><th>Windows</th></tr>
<tr><td>

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ✅    |
| Side Buttons         |               | ❌    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    | 
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ❌    |
| USB Host Mode        |               | ✅    |
| USB Device Mode      |               | ❌    |
| USB Power Delivery   |               | ❌    |
| Charging             |               | ❌    |
| WLAN                 |               | ❌    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ❌    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ❌    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

<td>

> [!IMPORTANT]
> Linux Requires: [Mainline Kernel](https://github.com/sm8450-mainline/linux/tree/tyalie).

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ✅    |
| Side Buttons         |               | ✅    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    | 
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ✅    |
| Temperature Sensor   |               | ✅    |
| Battery              |               | ✅    |
| USB Host Mode        |               | ✅    |
| USB Device Mode      |               | ✅    |
| USB Power Delivery   |               | ✅    |
| Charging             |               | ✅    |
| WLAN                 |               | ❌    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ✅    |
| Flashlight           |               | ✅    |
| Bluetooth            |               | ❌    |
| GPS                  |               | ❌    |
| Speakers             |               | ❌    |
| Microphone           |               | ❌    |
| GPU                  |               | ✅    |
| Camera               |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td></tr>
</table>

</details>

<details>
<summary><b><strong>Realme Devices</strong></b></summary>

## Realme GT Neo5 150W/240W/GT3

<img align="right" src="Resources/Pictures/Realme-GT-Neo5.png" width="400" alt="Preview">

**State:** Active <br>
**Codename:** senna_bc <br>
**Models:** 3

**Contributors:** [artempeshkov](https://github.com/artempeshkov/), [Rostislav Lastochkin](https://github.com/remtrik), [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:-------------|:-----:|
| Display            |              | ✅    |
| Internal Storage   |              | ✅    |
| Side Buttons       |              | ✅    |
| USB Host Mode      |              | ❌    |
| USB Device Mode    |              | ✅    |
| USB Power Delivery |              | ❌    |
| Mass Storage       |              | ✅    |
| Windows Boot       |              | ❌    |
| Linux Boot         |              | ❌    |

## Realme GT Neo5 SE

<img align="right" src="Resources/Pictures/Realme-GT-Neo5-SE.png" width="400" alt="Preview">

**State:** Active <br>
**Codename:** senna_a <br>

**Contributors:** [v1-727](https://github.com/v1-727/), [Rostislav Lastochkin](https://github.com/remtrik), [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:-------------|:-----:|
| Display            |              | ✅    |
| Internal Storage   |              | ✅    |
| Side Buttons       |              | ✅    |
| USB Host Mode      |              | ❌    |
| USB Device Mode    |              | ✅    |
| USB Power Delivery |              | ❌    |
| Mass Storage       |              | ✅    |
| Windows Boot       |              | ❌    |
| Linux Boot         |              | ❌    |

</details>

<details>
<summary><b><strong>Samsung Devices</strong></b></summary>

## Samsung Galaxy Z Flip 4

<table>
<tr><td>

> [!CAUTION]
> `BIT-10` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-Z-Flip-4.png" width="500" alt="Preview">

**State:** Inactive <br>
**Codename:** b4q

**Contributors:** [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description                                          | State |
|:-------------------|:-----------------------------------------------------|:-----:|
| Main Display       |                                                      | ✅    |
| Cover Display      |                                                      | ❌    |
| Internal Storage   |                                                      | ✅    |
| Side Buttons       |                                                      | ✅    |
| USB Host Mode      |                                                      | ❌    |
| USB Device Mode    | Requires a Reconnect if it was Connected during Boot | ✅    |
| USB Power Delivery |                                                      | ❌    |
| Mass Storage       |                                                      | ✅    |
| Windows Boot       |                                                      | ✅    |
| Linux Boot         |                                                      | ❌    |

### OS Status

<table>
<tr><th>Windows</th></tr>
<tr><td>

| Feature              | Description                                                                                                       | State |
|:---------------------|:------------------------------------------------------------------------------------------------------------------|:-----:|
| Internal Storage     | Needs [Special Setup](https://github.com/Project-Silicium/Guides/blob/main/Vendors/Samsung/Modding-UFS/README.md) | ✅    |
| Side Buttons         |                                                                                                                   | ❌    |
| Proximity Sensor     |                                                                                                                   | ❌    |
| Light Sensor         |                                                                                                                   | ❌    |
| Accelerometer Sensor |                                                                                                                   | ❌    |
| Compass Sensor       |                                                                                                                   | ❌    |
| Gyroscope Sensor     |                                                                                                                   | ❌    |
| Fingerprint Sensor   |                                                                                                                   | ❌    |
| Barometer Sensor     |                                                                                                                   | ❌    |
| Geomagnetic Sensor   |                                                                                                                   | ❌    |
| Hall Sensor          |                                                                                                                   | ❌    |
| Temperature Sensor   |                                                                                                                   | ❌    |
| Battery              |                                                                                                                   | ❌    |
| USB Host Mode        |                                                                                                                   | ❌    |
| USB Device Mode      |                                                                                                                   | ❌    |
| USB Power Delivery   |                                                                                                                   | ❌    |
| Charging             |                                                                                                                   | ❌    |
| WLAN                 |                                                                                                                   | ❌    |
| CPU                  |                                                                                                                   | ✅    |
| Touchscreen          |                                                                                                                   | ❌    |
| Bluetooth            |                                                                                                                   | ❌    |
| GPS                  |                                                                                                                   | ❌    |
| Speakers             |                                                                                                                   | ❌    |
| Microphone           |                                                                                                                   | ❌    |
| GPU                  |                                                                                                                   | ❌    |
| Camera               |                                                                                                                   | ❌    |
| Mobile Data          |                                                                                                                   | ❌    |
| Display              |                                                                                                                   | ✅    |
| Vibration            |                                                                                                                   | ❌    |

</td></tr>
</table>

</details>

<details>
<summary><b><strong>Xiaomi Devices</strong></b></summary>

## Xiaomi Poco F5

<img align="right" src="Resources/Pictures/Xiaomi-Poco-F5.png" width="500" alt="Preview">

**State:** Inactive <br>
**Codename:** marble

**Contributors:** [Yuzuru10](https://github.com/Yuzuru10/), [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description       | State |
|:-------------------|:------------------|:-----:|
| Display            |                   | ✅    |
| Internal Storage   |                   | ✅    |
| Side Buttons       |                   | ✅    |
| USB Host Mode      |                   | ❌    |
| USB Device Mode    |                   | ✅    |
| USB Power Delivery |                   | ❌    |
| Mass Storage       |                   | ✅    |
| Windows Boot       |                   | ❌    |
| Linux Boot         |                   | ❌    |

</details>

---

</details>

<details>
<summary><b><strong>Snapdragon 7s Gen 2/6 Gen 1 Devices</strong></b></summary>

<br>

<details>
<summary><b><strong>Xiaomi Devices</strong></b></summary>

## Xiaomi Redmi Note 13 Pro 5G

<img align="right" src="Resources/Pictures/Xiaomi-Redmi-Note-13-Pro-5G.png" width="500" alt="Preview">

**State:** Active <br>
**Codename:** garnet

**Contributors:** [iNUCi](https://github.com/iNUCi)

### UEFI Status

| Feature            | Description | State |
|:-------------------|:------------|:-----:|
| Display            |             | ✅    |
| Internal Storage   |             | ✅    |
| Side Buttons       |             | ✅    |
| USB Host Mode      |             | ❌    |
| USB Device Mode    |             | ✅    |
| USB Power Delivery |             | ❌    |
| Mass Storage       |             | ✅    |
| Windows Boot       |             | ❌    |
| Linux Boot         |             | ❔    |

</details>

---

</details>

<details>
<summary><b><strong>Snapdragon 8 Gen 1 Devices</strong></b></summary>

<br>

<table>
<tr><td>

> [!IMPORTANT]
> Only Windows Builds 26090 or higher Work.

</td></tr>
</table>

<details>
<summary><b><strong>Samsung Devices</strong></b></summary>

## Samsung Galaxy S22 5G

<table>
<tr><td>

> [!CAUTION]
> `BIT-12` Version is Required on this Device!

</td></tr>
</table>

<img align="right" src="Resources/Pictures/Samsung-Galaxy-S22-5G.jpg" width="400" alt="Preview">

**State:** Active <br>
**Codename:** r0q

**Contributors:** [Violet](https://github.com/ghatt-o/), [Robotix](https://github.com/Robotix22/)

### UEFI Status

| Feature            | Description                                          | State |
|:-------------------|:-----------------------------------------------------|:-----:|
| Display            |                                                      | ✅    |
| Internal Storage   |                                                      | ✅    |
| Side Buttons       | No power button                                      | ⚠️    |
| USB Host Mode      |                                                      | ❌    |
| USB Device Mode    | Requires a Reconnect if it was Connected during Boot | ✅    |
| USB Power Delivery |                                                      | ❌    |
| Mass Storage       |                                                      | ✅    |
| Windows Boot       |                                                      | ✅    |
| Linux Boot         |                                                      | ✅    |

### OS Status

<table>
<tr><th>Linux</th></tr>
<tr><td>

> [!IMPORTANT]
> Linux Requires: [Mainline Kernel](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/).

> [!NOTE]
> The PostmarketOS Site for this Device can be Found [here](https://wiki.postmarketos.org/wiki/Samsung_Galaxy_S22_5G_(samsung-r0q)).

| Feature              | Description   | State |
|:---------------------|:--------------|:-----:|
| Internal Storage     |               | ✅    |
| Side Buttons         |               | ✅    |
| Proximity Sensor     |               | ❌    |
| Light Sensor         |               | ❌    |
| Accelerometer Sensor |               | ❌    |
| Compass Sensor       |               | ❌    | 
| Gyroscope Sensor     |               | ❌    |
| Fingerprint Sensor   |               | ❌    |
| NFC Sensor           |               | ❌    |
| Temperature Sensor   |               | ❌    |
| Battery              |               | ✅    |
| USB Host Mode        |               | ❔    |
| USB Device Mode      |               | ✅    |
| USB Power Delivery   |               | ❔    |
| Charging             | Slow Charging | ✅    |
| WLAN                 |               | ✅    |
| CPU                  |               | ✅    |
| Touchscreen          |               | ✅    |
| Bluetooth            |               | ✅    |
| GPS                  |               | ❌    |
| Speakers             |               | ✅    |
| Microphone           |               | ❌    |
| GPU                  |               | ✅    |
| Camera               |               | ❌    |
| Flashlight           |               | ❌    |
| Mobile Data          |               | ❌    |
| Display              |               | ✅    | 
| Vibration            |               | ❌    |

</td></tr>
</table>

<table>
<tr><th>Windows</th></tr>
<tr><td>

> [!IMPORTANT]
> Needs [Windows Drivers](https://github.com/Robotix22/windows_silicon_qcom_waipio/).

| Feature              | Description                                                                                                       | State |
|:---------------------|:------------------------------------------------------------------------------------------------------------------|:-----:|
| In