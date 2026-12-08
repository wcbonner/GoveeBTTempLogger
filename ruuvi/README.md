# Ruuvi Tag Information
I purchased a RuuviTag Pro Sensor and have been working with it because my Victron gateway will recognize and record data from it. 
They are significantly more expensive than the Govee tags and are well documented. The Ruuvi Tag is a popular bluetooth temperature and humidity sensor. It has a different bluetooth protocol than the Govee devices. 
I have added code to decode the Ruuvi Tag data and write it to the log files in a similar format to the Govee devices. 

https://ruuvi.com/

## RuuviTag Pro Sensor – (4in1) temperature, humidity, pressure, motion
![image](tuote-ruuvitag-pro-4in1-en-300x300.webp)

## RuuviTag Pro Sensor – (3in1) temperature, humidity, motion
![image](tuote-ruuvitag-pro-3in1-en-300x300.webp)

## RuuviTag Pro Sensor – (2in1) temperature, motion. Waterproof.
![image](tuote-ruuvitag-pro-2in1-en-300x300.webp)

## Data format 5 (RAWv2)
https://docs.ruuvi.com/communication/bluetooth-advertisements/data-format-5-rawv2

The data is decoded from "Manufacturer Specific Data" -field, for more details please check Bluetooth Advertisements section. 
Manufacturer ID is `0x0499`, which is transmitted as `0x9904` in raw data. The actual data payload is:

| Offset | Allowed values | Description |
| --- | --- | --- |
| 0 | 5 | Data format (8bit) |
| 1-2 | -32767 ... 32767 | Temperature in 0.005 degrees |
| 3-4 | 0 ... 40 000 | Humidity (16bit unsigned) in 0.0025% (0-163.83% range, though realistically 0-100%) |
| 5-6 | 0 ... 65534 | Pressure (16bit unsigned) in 1 Pa units, with offset of -50 000 Pa |
| 7-8 | -32767 ... 32767 | Acceleration-X (Most Significant Byte first) |
| 9-10 | -32767 ... 32767 | Acceleration-Y (Most Significant Byte first) |
| 11-12 | -32767 ... 32767 | Acceleration-Z (Most Significant Byte first) |
| 13-14 | 0 ... 2046, 0 ... 30 | Power info (11+5bit unsigned), first 11 bits is the battery voltage above 1.6V, in millivolts (1.6V to 3.646V range). Last 5 bits unsigned are the TX power above -40dBm, in 2dBm steps. (-40dBm to +20dBm range) |
| 15 | 0 ... 254 | Movement counter (8 bit unsigned), incremented by motion detection interrupts from accelerometer |
| 16-17 | 0 ... 65534 | Measurement sequence number (16 bit unsigned), each time a measurement is taken, this is incremented by one, used for measurement de-duplication. Depending on the transmit interval, multiple packets with the same measurements can be sent, and there may be measurements that never were sent. |
| 18-23 | Any valid mac | 48bit MAC address. |

Not available is signified by largest presentable number for unsigned values, smallest presentable number for signed values 
and all bits set for mac. All fields are MSB first 2-complement, i.e. `0xFC18` is read as `-1000` and `0x03E8` is read as `1000`. 
If original data overflows the data format, data is clipped to closests value that can be represented. For example 
temperature 170.00 C becomes 163.835 C and acceleration -40.000 G becomes -32.767 G.

## Data field descriptions
### Temperature
Values supported: (-163.835 °C to +163.835 °C in 0.005 °C increments.

Example

| Value | Measurement |
| --- | --- |
| 0x0000 | 0 °C |
| 0x01C3 | +2.255 °C |
| 0xFE3D | -2.255 °C |
| 0x8000 | Invalid / not available |


### Humidity
Values supported: 0.0 % to 100 % in 0.0025 % increments. Higher values than 100 % are possible, but they generally indicate a faulty or miscalibrated sensor.

Example

| Value | Measurement |
| --- | --- |
| 0 | 0% |
| 10010 | 25.025% |
| 40000 | 100.0% |
| 65535 | Invalid / not available |

### Atmospheric Pressure
Values supported: 50000 Pa to 115536 Pa in 1 Pa increments.

Example

| Value | Measurement |
| --- | --- |
| 00000 | 50000 Pa |
| 51325 | 101325 Pa (average sea-level pressure) |
| 65534 | 115534 Pa |
| 65535 | Invalid / not available |

### Acceleration
Values supported: -32767 to 32767 (mG), however the sensor on RuuviTag supports only 16 G max (2 G in default configuration). Values are 2-complement int16_t, MSB first. All channels are identical.

Example

| Value | Measurement |
| --- | --- |
| 0xFC18 | -1000 mG |
| 0x03E8 | 1000 mG |
| 0x8000 | Invalid / not available |

### Battery voltage
Values supported: 1600 mV to 3647 mV in 1 mV increments, practically 1800 ... 3600 mV.

Example

| Value | Measurement |
| --- | --- |
| 0000 | 1600 mV |
| 1400 | 3000 mV |
| 2047 | Invalid / not available |


### Tx Power
Values supported: -40 dBm to +22 dBm in 2 dBm increments.

Example

| Value | Measurement |
| --- | --- |
| 00 | -40 dBm |
| 22 | +4 dBm |
| 31 | Invalid / not available |


### Movement counter
Movement counter is one-byte counter which gets triggered when LIS2DH12 gives "activity interrupt". Sensitivity depends on the firmware, by default the sensitivity is a movement over 64 mG. The counter will roll over. Movement is deduced by "rate of change". Please note that the highest valid value is 254, and 255 is reserved for the "not available".

Example

| Value | Measurement |
| --- | --- |
| 00 | 0 counts |
| 100 | 100 counts |
| 255 | Invalid / not available |

### Measurement sequence number
Measurement sequence number gets incremented by one for every measurement. It can be used to gauge signal quality and packet loss as well as to deduplicate data entries. You should note that the measurement sequence refers to data rather than transmission, so you might receive many transmissions with the same measurement sequence number. Please note that the highest valid value is 65534, and 65535 is reserved for the "not available".

Example

| Value | Measurement |
| --- | --- |
| 0000 | 0 counts |
| 1000 | 1000 counts |
| 65535 | Invalid / not available |

## HCI Example output
```
wim@WimPi5:~ $ ../visualstudio/projects/GoveeBTTempLogger/bin/ARM64/Debug/GoveeBTTempLogger.out --HCI --controller 2C:CF:67:0B:78:71 --verbose 3 --only DD:4C:E8:7A:11:6E
[2026-04-17T12:05:35] GoveeBTTempLogger Version (non-CMake) Built on: Apr 17 2026 at 12:05:17
[                   ]  verbose: 3
[                   ]      log: ""
[                   ]    cache: ""
[                   ]      svg: ""
[                   ]  battery: 0
[                   ]   minmax: 0
[                   ]  celsius: false
[                   ] titlemap: ""
[                   ]     time: 60
[                   ]  average: 5
[                   ] download: 0 (days betwen data download)
[                   ]  passive: false
[                   ] no-bluetooth: false
[                   ]      HCI: true
[                   ] only listening to: [DD:4C:E8:7A:11:6E]
[2026-04-17T12:05:35] /dev/rfkill 0 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:05:35] /dev/rfkill 2 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:05:35] /dev/rfkill 3 Wireless LAN, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:05:35] /dev/rfkill 11 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:05:35] /dev/rfkill 0 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:05:35] /dev/rfkill 2 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:05:35] /dev/rfkill 3 Wireless LAN, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:05:35] /dev/rfkill 11 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[                   ] Host Controller Address: 04:7F:0E:00:FD:5C BlueTooth Device ID: 0 HCI Name: hci0
[                   ] Host Controller Address: F4:4E:FC:A0:F7:DA BlueTooth Device ID: 1 HCI Name: hci1
[                   ] Host Controller Address: 2C:CF:67:0B:78:71 BlueTooth Device ID: 2 HCI Name: hci2
[                   ] BlueToothDevice_ID: 2
[                   ] Reset device: hci2. Success(0)
[                   ] DOWN device: hci2. Success(0)
[                   ] UP device: hci2. Success(0)
[2026-04-17T12:05:35] Using Controller Address: 2C:CF:67:0B:78:71
[2026-04-17T12:05:35] LocalName: WimPi5 #3
[2026-04-17T12:05:35] BlueTooth Address Filter: [DD:4C:E8:7A:11:6E]
[2026-04-17T12:05:35] Scanning Stopped.
[2026-04-17T12:05:35] BlueTooth Address Filter: [DD:4C:E8:7A:11:6E]
[2026-04-17T12:05:35] Scanning Started. ScanInterval(11.25 msec) ScanWindow(11.25 msec) ScanType(1)
[2026-04-17T12:05:36] 46 [DD:4C:E8:7A:11:6E] (Flags) 06 (Manu) 0499:051C012806CE230390FE34FFD0C0765AF615DD4CE87A116E (Temp) 35.8°C (Humidity) 25.62% (Pressure) 1027.71 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.912 g (AccelerationY) -0.460 g (AccelerationZ) -0.048 g (MovementCounter) 90 (MeasurementSequenceNumber) 62997 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:05:45] 46 [DD:4C:E8:7A:11:6E] (Flags) 06 (Manu) 0499:051C0227FBCE20038CFE38FFC8C0765AF618DD4CE87A116E (Temp) 35.9°C (Humidity) 25.59% (Pressure) 1027.68 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.908 g (AccelerationY) -0.456 g (AccelerationZ) -0.056 g (MovementCounter) 90 (MeasurementSequenceNumber) 63000 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:05:47] 46 [DD:4C:E8:7A:11:6E] (Flags) 06 (Manu) 0499:051C0227F0CE20038CFE34FFCCC0765AF619DD4CE87A116E (Temp) 35.9°C (Humidity) 25.56% (Pressure) 1027.68 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.908 g (AccelerationY) -0.460 g (AccelerationZ) -0.052 g (MovementCounter) 90 (MeasurementSequenceNumber) 63001 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:05:52] 46 [DD:4C:E8:7A:11:6E] (Flags) 06 (Manu) 0499:051C0227EECE200388FE38FFC0C0765AF61BDD4CE87A116E (Temp) 35.9°C (Humidity) 25.55% (Pressure) 1027.68 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.904 g (AccelerationY) -0.456 g (AccelerationZ) -0.064 g (MovementCounter) 90 (MeasurementSequenceNumber) 63003 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
^C***************** SIGINT: Caught Ctrl-C, finishing loop and quitting. *****************
[2026-04-17T12:05:56] Scanning Stopped.
GoveeBTTempLogger Version (non-CMake) Built on: Apr 17 2026 at 12:05:17 (exiting)
```

## dBus Example output
```
wim@WimPi5:~ $ ../visualstudio/projects/GoveeBTTempLogger/bin/ARM64/Debug/GoveeBTTempLogger.out --controller 2C:CF:67:0B:78:71 --verbose 3 --only DD:4C:E8:7A:11:6E
[2026-04-17T12:17:42] GoveeBTTempLogger Version (non-CMake) Built on: Apr 17 2026 at 12:05:17
[                   ]  verbose: 3
[                   ]      log: ""
[                   ]    cache: ""
[                   ]      svg: ""
[                   ]  battery: 0
[                   ]   minmax: 0
[                   ]  celsius: false
[                   ] titlemap: ""
[                   ]     time: 60
[                   ]  average: 5
[                   ] download: 0 (days betwen data download)
[                   ]  passive: false
[                   ] no-bluetooth: false
[                   ]      HCI: false
[                   ] only listening to: [DD:4C:E8:7A:11:6E]
[2026-04-17T12:17:42] /dev/rfkill 0 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:17:42] /dev/rfkill 2 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:17:42] /dev/rfkill 3 Wireless LAN, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:17:42] /dev/rfkill 11 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:17:42] /dev/rfkill 0 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:17:42] /dev/rfkill 2 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:17:42] /dev/rfkill 3 Wireless LAN, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:17:42] /dev/rfkill 11 Bluetooth, Blocked: NO (Soft: no, Hard: no)
[2026-04-17T12:17:42] D-Bus connection ":1.834" Opened
[                   ] bluez_find_adapters ":1.834"
[                   ] /: org.freedesktop.DBus.ObjectManager: GetManagedObjects
[                   ]   Message Type: method_return
[                   ]      Signature: a{oa{sa{sv}}}
[                   ]    Destination: :1.834
[                   ]         Sender: :1.2
[                   ]        Object Path: /org/bluez
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.AgentManager1
[                   ]             String: org.bluez.ProfileManager1
[                   ]             String: org.bluez.HealthManager1
[                   ]        Object Path: /org/bluez/hci1
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Adapter1
[                   ]                Address: F4:4E:FC:A0:F7:DA
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]             String: org.bluez.BatteryProviderManager1
[                   ]             String: org.bluez.GattManager1
[                   ]             String: org.bluez.Media1
[                   ]             String: org.bluez.NetworkServer1
[                   ]             String: org.bluez.SimAccess1
[                   ]             String: org.bluez.LEAdvertisingManager1
[                   ]        Object Path: /org/bluez/hci1/dev_70_6F_C8_23_FA_5B
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_FD_B6_2F_B9_DF_0D
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_C0_FB_7E_F8_BF_5D
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_C4_E8_05_0B_8B_30
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_E0_AA_D9_8E_F9_49
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_C0_0E_D3_45_4A_63
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_61_2D_2D_20_C5_09
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_04_44_66_F5_62_0A
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_A4_C1_38_DC_CC_3D
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_E3_5E_CC_21_5C_0F
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_E3_8E_C8_C1_98_9A
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_A4_C1_38_0D_42_7B
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_A4_C1_38_05_C7_A1
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_E3_60_59_21_80_65
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_A4_C1_38_D5_A3_3B
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_DD_4C_E8_7A_11_6E
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_A4_C1_38_37_BC_AE
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_A4_C1_38_0D_3B_10
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_D0_35_33_33_44_03
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_D3_21_C4_06_25_0D
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_50_04_49_74_9E_B2
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_C2_35_33_30_25_50
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_D2_AF_09_4A_F0_4E
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_D3_D1_90_54_EB_F0
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_CE_A5_D7_7B_CD_81
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_C3_36_35_30_61_77
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_E3_60_59_23_14_7D
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_E3_9C_25_49_FC_68
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci1/dev_0B_A0_89_1A_42_A7
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Device1
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]        Object Path: /org/bluez/hci2
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Adapter1
[                   ]                Address: 2C:CF:67:0B:78:71
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]             String: org.bluez.BatteryProviderManager1
[                   ]             String: org.bluez.GattManager1
[                   ]             String: org.bluez.Media1
[                   ]             String: org.bluez.NetworkServer1
[                   ]             String: org.bluez.SimAccess1
[                   ]             String: org.bluez.LEAdvertisingManager1
[                   ]        Object Path: /org/bluez/hci0
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.Adapter1
[                   ]                Address: 04:7F:0E:00:FD:5C
[                   ]             String: org.freedesktop.DBus.Properties
[                   ]             String: org.bluez.BatteryProviderManager1
[                   ]             String: org.bluez.GattManager1
[                   ]             String: org.bluez.Media1
[                   ]             String: org.bluez.NetworkServer1
[                   ]             String: org.bluez.SimAccess1
[                   ]             String: org.bluez.LEAdvertisingManager1
[                   ]        Object Path: /org/bluez/test
[                   ]             String: org.freedesktop.DBus.Introspectable
[                   ]             String: org.bluez.SimAccessTest1
[                   ] Host Controller Address: 04:7F:0E:00:FD:5C BlueZ Adapter Path: /org/bluez/hci0
[                   ] Host Controller Address: 2C:CF:67:0B:78:71 BlueZ Adapter Path: /org/bluez/hci2
[                   ] Host Controller Address: F4:4E:FC:A0:F7:DA BlueZ Adapter Path: /org/bluez/hci1
[                   ] /org/bluez/hci2: org.freedesktop.DBus.Properties: SetPowered: true
[                   ] /org/bluez/hci2: org.bluez.Adapter1: SetDiscoveryFilter
[                   ] /: org.freedesktop.DBus.ObjectManager: GetManagedObjects
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_70_6F_C8_23_FA_5B
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_FD_B6_2F_B9_DF_0D
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_C0_FB_7E_F8_BF_5D
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_C4_E8_05_0B_8B_30
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_E0_AA_D9_8E_F9_49
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_C0_0E_D3_45_4A_63
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_61_2D_2D_20_C5_09
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_04_44_66_F5_62_0A
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_A4_C1_38_DC_CC_3D
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_E3_5E_CC_21_5C_0F
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_E3_8E_C8_C1_98_9A
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_A4_C1_38_0D_42_7B
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_A4_C1_38_05_C7_A1
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_E3_60_59_21_80_65
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_A4_C1_38_D5_A3_3B
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_DD_4C_E8_7A_11_6E
[2026-04-17T12:17:42] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c872747ce17038cfe34ffd0c0765af72edd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.59 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.908 g (AccelerationY) -0.460 g (AccelerationZ) -0.048 g (MovementCounter) 90 (MeasurementSequenceNumber) 63278 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_A4_C1_38_37_BC_AE
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_A4_C1_38_0D_3B_10
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_D0_35_33_33_44_03
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_D3_21_C4_06_25_0D
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_50_04_49_74_9E_B2
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_C2_35_33_30_25_50
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_D2_AF_09_4A_F0_4E
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_D3_D1_90_54_EB_F0
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_CE_A5_D7_7B_CD_81
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_C3_36_35_30_61_77
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_E3_60_59_23_14_7D
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_E3_9C_25_49_FC_68
[2026-04-17T12:17:42]        Object Path: /org/bluez/hci1/dev_0B_A0_89_1A_42_A7
[                   ] /org/bluez/hci2: org.bluez.Adapter1: StartDiscovery
[                   ] Add Match Rule: "type='signal',sender='org.bluez',member='InterfacesAdded'"
[                   ] Add Match Rule: "type='signal',sender='org.bluez',member='PropertiesChanged'"
[2026-04-17T12:17:42] 60 seconds or more have passed. Writing LOG Files
[2026-04-17T12:17:44] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:44] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:44] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:44] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:44] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:45] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:45] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:45] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:45] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:45] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:46] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:46] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:46] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:46] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:46] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:46] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8a2748ce150380fe38ffc4c0765af730dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.57 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.896 g (AccelerationY) -0.456 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63280 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:46] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8c2746ce1b0388fe34ffc4c0765af731dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.63 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.904 g (AccelerationY) -0.460 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63281 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
[2026-04-17T12:17:46] [DD:4C:E8:7A:11:6E] ManufacturerData: 0499:051c8c2746ce1b0388fe34ffc4c0765af731dd4ce87a116e (Temp) 36.5°C (Humidity) 25.14% (Pressure) 1027.63 hPa (Battery) 3.139 V (TXPower)   4 dBm (AccelerationX)  0.904 g (AccelerationY) -0.460 g (AccelerationZ) -0.060 g (MovementCounter) 90 (MeasurementSequenceNumber) 63281 (BluetoothAddress) DD:4C:E8:7A:11:6E (Ruuvi)
^C***************** SIGINT: Caught Ctrl-C, finishing loop and quitting. *****************
[                   ] Remove Match Rule: "type='signal',sender='org.bluez',member='InterfacesAdded'"
[                   ] Remove Match Rule: "type='signal',sender='org.bluez',member='PropertiesChanged'"
[                   ] /org/bluez/hci2: org.bluez.Adapter1: StopDiscovery
[2026-04-17T12:17:47] D-Bus connection ":1.834" Closed
GoveeBTTempLogger Version (non-CMake) Built on: Apr 17 2026 at 12:05:17 (exiting)
```

## Communicate with Ruuvi sensor devices via Bluetooth
### Bluetooth connection
#### Creating a connection
The Ruuvi advertises itself in connectable, scannable mode in 1 MBit / s PHY. The scan response contains full device name “Ruuvi XXXX” and UUID of Nordic UART Service (NUS).

The central must request for scan responses (active scan) and connect to a device with matching scan response. Advertising payload should be ignored.

The Ruuvi has 3 services: Nordic Buttonless DFU service (DFU), Device Information Service (DIS) and NUS. NUS is used for most of the application communication with the device.

In development versions of firmware there is 120 second delay from starting of the connection in which the central must complete the registration process and register to NUS TX Notfications. If the deadline is not met, tag assumes that there is a software lockup and reboots. In production versions this deadline is 12 seconds.

![image](ruuvi-connection-flow.svg)

## Read logged history - RuuviTag
https://docs.ruuvi.com/communication/bluetooth-connection/nordic-uart-service-nus/log-read
https://github.com/ruuvi/ruuvi.air.ble_nus
### Log read flow
The log read is initiated by central which requests for the type of data and time range of the logs. The log is read with command that has a header destination set to physical quantity being read, source to any and type as a log read. The payload is two 32-bit timestamps, seconds since unix epoch. First timestamp is current time, and second time is the lower bound of log data timestamps. For example if the timestamps are 1567047917 and 1566047917 data from time between 2019-08-13 13:18 and 2019-08-29 03:05 is sent.

The logs are sent in format where header destination is the source of read command, source is the physical quantity and type is log write. Payload is 4 bytes of timestamp and 4 bytes of value. Interpretation of value depends on the type of data, possible types are listed below.

When the log buffer is sent and no more data remains, a special message with the entire payload set to 0xFF is sent. It should be noted that there is no way to send only “missing sections” of data from the middle of the logs, logs are always retrieved to the end of the stored data.

## Example communication - read temperature

| Device | Header | Payload | Description |
| --- | -- | -- | -- |
| Central | 0x30 30 11 | 5D6740ED 5D57FEAD | “To: temperature. From: temperature. Action: read log data. Clock is 2019-08-29 03:05 now, start from 2019-08-13 13:18” |
| Peripheral | 0x30 30 10 | 5D57FEAD 000000098D | “To: temperature. From: temperature. Action: write log data. Temperature at 2019-08-13 13:18 24.45 C“ |
| . | . | . | Log entry |
| . | . | . | Log entry |
| Peripheral | 0x30 30 10 | 0x5D6740ED FFFFF8AC | “To: temperature. From: temperature. Action: write log data. Temperature at 2019-08-29 0305 -18.76 C” |
| Peripheral | 0x30 30 10 | 0xFFFFFFFF FFFFFFFF | “To: temperature. From: temperature. Action: write log data. No more logs” |

## Example communication - read all environmental data

| Device | Header | Payload | Description |
| --- | -- | -- | -- |
| Central | 0x3A 3A 11 | 0x5D6740ED 5D57FEAD | “To: environmental. From: environmental. Action: read log data. Clock is 2019-08-29 03:05 now, start from 2019-08-13 13:18” |
| Peripheral | 0x3A 30 10 | 5D57FEAD 000000098D | “To: environmental. From: temperature. Action: write log data. Temperature at 2019-08-13 13:18 24.45 C“ |
| Peripheral | 0x3A 31 10 | 5D57FEAD 000000098D | “To: environmental. From: humidity. Action: write log data. Humidity at 2019-08-13 13:18 24.45 RH-%“ |
| Peripheral | 0x3A 32 10 | 5D57FEAD 000000098D | “To: environmental. From: pressure. Action: write log data. Pressure at 2019-08-13 13:18 2445 Pa“ |
| . | . | . | Log entry |
| . | . | . | Log entry |
| . | . | . | Log entry |
| Peripheral | 0x3A 3A 10 | 0xFFFFFFFF FFFFFFFF | “To: environmental. From: environmental. Action: write log data. No more logs” |

## Data endpoints

| Endpoint byte | Value | Interpretation |
| --- | --- | --- |
| 0x30 | Temperature | int32_t, 0.01 C per LSB |
| 0x31 | Humidity | uint32_t, 0.01 RH-% per LSB |
| 0x32 | Air pressure | uint32_t, 1 Pa per LSB |
| 0x3A | All environmental values | Special value which can be used to query all environmental data at once. |	

## BLE Scanner RuuviTag top level 
![image](20261117_005235000_iOS.jpg)

## BLE Scanner RuuviTag Service Level
![image](20261117_005301000_iOS.jpg)

## BLE Scanner RuuviTag Characteristic level
![image](20261117_005404000_iOS.png)

## HCI Download Example output
I'm attempting to learn the logging extents of the RuuviTag via HCI download. The following is an example output from a session where I ask for data from the last seven days:

```
[2026-12-07T15:25:48] 46 [E6:C9:43:1A:6C:F5] (Flags) 06 (Manu) 0499:050DE15727CE00FFFCFFE003FCA45675C36EE6C9431A6CF5 (Temp) 17.8°C (Humidity) 55.78% (Pressure) 1027.36 hPa (Battery) 66% (TXPower)  4 dBm (AccelerationX) -0.004 g (AccelerationY) -0.032 g (AccelerationZ)  1.020 g (MovementCounter) 117 (MeasurementSequenceNumber) 50030 (BluetoothAddress) E6:C9:43:1A:6C:F5 (Ruuvi) (Connectable Undirected Advertising)
[2026-12-07T15:25:48] 45 [E6:C9:43:1A:6C:F5] (UUID) 50eada30-8883-b89f-604f-15f30100c98e (Name) Ruuvi 6CF5 (Scan Response)
[                   ] BlueZ_HCI_ConnectAndDownload E6:C9:43:1A:6C:F5
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] hci_le_create_conn Return(0) handle (0040)
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] Connected L2CAP LE connection on ATT channel: 4 BDADDR_LE_RANDOM
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] ==> Read By Group Type Request, GATT Primary Service Declaration, Handles: 0x0001..0xffff
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] <== Handles: 0x0001..0x0009 UUID: 1800 (Generic Access)
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] <== Handles: 0x000a..0x000d UUID: 1801 (Generic Attribute)
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] <== Handles: 0x000e..0x0011 UUID: fe59
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] ==> Read By Group Type Request, GATT Primary Service Declaration, Handles: 0x0012..0xffff
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] <== Handles: 0x0012..0x001c UUID: 180a (Device Information)
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] ==> Read By Group Type Request, GATT Primary Service Declaration, Handles: 0x001d..0xffff
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] <== Handles: 0x001d..0xffff UUID: 6e400001-b5a3-f393-e0a9-e50e24dcca9e
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] ==> Read By Group Type Request, GATT Primary Service Declaration, Handles: 0x0000..0xffff
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_GRP_TYPE_REQ GATT_PRIM_SVC_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Include Declaration, Handles: 0x0001..0x0009
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_INCLUDE_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:49] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x0001..0x0009
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== Handles: 0x0002..0x0003 Characteristic Properties: 0x02 UUID: 2a00 (Device Name)
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x09 Characteristic: 0x0003 UUID: 2a00 (Device Name)
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== Handles: 0x0004..0x0005 Characteristic Properties: 0x02 UUID: 2a01 (Appearance)
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x09 Characteristic: 0x0005 UUID: 2a01 (Appearance)
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== Handles: 0x0006..0x0007 Characteristic Properties: 0x02 UUID: 2a04 (Peripheral Preferred Connection Parameters)
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x09 Characteristic: 0x0007 UUID: 2a04 (Peripheral Preferred Connection Parameters)
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x0007..0x0009
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== Handles: 0x0008..0x0009 Characteristic Properties: 0x02 UUID: 2aa6 (Central Address Resolution)
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x09 Characteristic: 0x0009 UUID: 2aa6 (Central Address Resolution)
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x0009..0x0009
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_CHARAC_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Include Declaration, Handles: 0x000a..0x000d
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_INCLUDE_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x000a..0x000d
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== Handles: 0x000b..0x000c Characteristic Properties: 0x20 UUID: 2a05 (Service Changed)
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x0d Characteristic: 0x000c UUID: 2a05 (Service Changed)
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x000c..0x000d
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_CHARAC_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Include Declaration, Handles: 0x000e..0x0011
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_INCLUDE_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x000e..0x0011
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== Handles: 0x000f..0x0010 Characteristic Properties: 0x28 UUID: 8ec90003-f315-4f60-9fb8-838830daea50
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x11 Characteristic: 0x0010 UUID: 8ec90003-f315-4f60-9fb8-838830daea50
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x0010..0x0011
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_CHARAC_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Include Declaration, Handles: 0x0012..0x001c
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_INCLUDE_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:50] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x0012..0x001c
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== Handles: 0x0013..0x0014 Characteristic Properties: 0x02 UUID: 2a29 (Manufacturer Name String)
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x1c Characteristic: 0x0014 UUID: 2a29 (Manufacturer Name String)
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== Handles: 0x0015..0x0016 Characteristic Properties: 0x02 UUID: 2a24 (Model Number String)
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x1c Characteristic: 0x0016 UUID: 2a24 (Model Number String)
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== Handles: 0x0017..0x0018 Characteristic Properties: 0x02 UUID: 2a25
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x1c Characteristic: 0x0018 UUID: 2a25
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x0018..0x001c
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== Handles: 0x0019..0x001a Characteristic Properties: 0x02 UUID: 2a27 (Hardware Revision String)
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x1c Characteristic: 0x001a UUID: 2a27 (Hardware Revision String)
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== Handles: 0x001b..0x001c Characteristic Properties: 0x02 UUID: 2a26 (Firmware Revision String)
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0x1c Characteristic: 0x001c UUID: 2a26 (Firmware Revision String)
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x001c..0x001c
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_CHARAC_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Include Declaration, Handles: 0x001d..0xffff
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_INCLUDE_UUID BT_ATT_OP_ERROR_RSP
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x001d..0xffff
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== Handles: 0x001e..0x001f Characteristic Properties: 0x0c UUID: 6e400002-b5a3-f393-e0a9-e50e24dcca9e
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0xffff Characteristic: 0x001f UUID: 6e400002-b5a3-f393-e0a9-e50e24dcca9e
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x001f..0xffff
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== Handles: 0x0020..0x0021 Characteristic Properties: 0x10 UUID: 6e400003-b5a3-f393-e0a9-e50e24dcca9e
[                   ] [E6:C9:43:1A:6C:F5] <== Service: 0xffff Characteristic: 0x0021 UUID: 6e400003-b5a3-f393-e0a9-e50e24dcca9e
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x0021..0xffff
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_CHARAC_UUID BT_ATT_OP_ERROR_RSP
[-------------------] Service Handles: 0x0001..0x0009 UUID: 1800 (Generic Access)
[                   ] Characteristic Handles: 0x0002..0x0003 UUID: 2a00 (Device Name) Properties: 0x02 (Read)
[                   ] Characteristic Handles: 0x0004..0x0005 UUID: 2a01 (Appearance) Properties: 0x02 (Read)
[                   ] Characteristic Handles: 0x0006..0x0007 UUID: 2a04 (Peripheral Preferred Connection Parameters) Properties: 0x02 (Read)
[                   ] Characteristic Handles: 0x0008..0x0009 UUID: 2aa6 (Central Address Resolution) Properties: 0x02 (Read)
[-------------------] Service Handles: 0x000a..0x000d UUID: 1801 (Generic Attribute)
[                   ] Characteristic Handles: 0x000b..0x000c UUID: 2a05 (Service Changed) Properties: 0x20 (Indicate)
[-------------------] Service Handles: 0x000e..0x0011 UUID: fe59
[                   ] Characteristic Handles: 0x000f..0x0010 UUID: 8ec90003-f315-4f60-9fb8-838830daea50 Properties: 0x28 (Write) (Indicate)
[-------------------] Service Handles: 0x0012..0x001c UUID: 180a (Device Information)
[                   ] Characteristic Handles: 0x0013..0x0014 UUID: 2a29 (Manufacturer Name String) Properties: 0x02 (Read)
[                   ] Characteristic Handles: 0x0015..0x0016 UUID: 2a24 (Model Number String) Properties: 0x02 (Read)
[                   ] Characteristic Handles: 0x0017..0x0018 UUID: 2a25 Properties: 0x02 (Read)
[                   ] Characteristic Handles: 0x0019..0x001a UUID: 2a27 (Hardware Revision String) Properties: 0x02 (Read)
[                   ] Characteristic Handles: 0x001b..0x001c UUID: 2a26 (Firmware Revision String) Properties: 0x02 (Read)
[-------------------] Service Handles: 0x001d..0xffff UUID: 6e400001-b5a3-f393-e0a9-e50e24dcca9e
[                   ] Characteristic Handles: 0x001e..0x001f UUID: 6e400002-b5a3-f393-e0a9-e50e24dcca9e Properties: 0x0c (Write Without Response) (Write)
[                   ] Characteristic Handles: 0x0020..0x0021 UUID: 6e400003-b5a3-f393-e0a9-e50e24dcca9e Properties: 0x10 (Notify)
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> BT_ATT_OP_WRITE_REQ Handle: 0022 Value: 0100 (EnableNotification)
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_WRITE_RSP
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> BT_ATT_OP_READ_REQ Handle: 0014
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_RSP Value: 527575766920496e6e6f766174696f6e73204c7464 : Ruuvi Innovations Ltd
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> BT_ATT_OP_READ_REQ Handle: 0016
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_RSP Value: 52757576695461672042 : RuuviTag B
[2026-12-07T15:25:51] [E6:C9:43:1A:6C:F5] ==> BT_ATT_OP_READ_REQ Handle: 0018
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_RSP Value: 44383a34413a45353a41373a44373a37333a33413a33 : D8:4A:E5:A7:D7:73:3A:3
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] ==> BT_ATT_OP_READ_REQ Handle: 001a
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_RSP Value: 436865636b20504342 : Check PCB
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] ==> BT_ATT_OP_READ_REQ Handle: 001c
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_READ_RSP Value: 52757576692046572076332e33312e312b6465666175 : Ruuvi FW v3.31.1+defau
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] ==> BT_ATT_OP_WRITE_CMD      Handle: 001f Value: 3a3a116b1740806b0a1180 (Nordic RX) (all) (all) (TX) 2026-11-27T23:25:52 2026-12-07T23:25:52
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1287b200002064 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:28:18 82.92%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1287b200018e6a (Nordic TX) (all) (pres) (RX) 2026-12-04T09:28:18 1019.94 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1287b200000379 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:28:18 8.89°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1288de00002057 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:33:18 82.79%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1288de00018e72 (Nordic TX) (all) (pres) (RX) 2026-12-04T09:33:18 1020.02 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1288de00000378 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:33:18 8.88°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b128a0b0000204f (Nordic TX) (all) (humi) (RX) 2026-12-04T09:38:19 82.71%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b128a0b00018e76 (Nordic TX) (all) (pres) (RX) 2026-12-04T09:38:19 1020.06 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b128a0b00000374 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:38:19 8.84°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b128b3800002050 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:43:20 82.72%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b128b3800018e76 (Nordic TX) (all) (pres) (RX) 2026-12-04T09:43:20 1020.06 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b128b3800000370 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:43:20 8.80°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b128c6400002051 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:48:20 82.73%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b128c6400018e7f (Nordic TX) (all) (pres) (RX) 2026-12-04T09:48:20 1020.15 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b128c640000036d (Nordic TX) (all) (temp) (RX) 2026-12-04T09:48:20 8.77°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b128d9100002054 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:53:21 82.76%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b128d9100018e88 (Nordic TX) (all) (pres) (RX) 2026-12-04T09:53:21 1020.24 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b128d910000036b (Nordic TX) (all) (temp) (RX) 2026-12-04T09:53:21 8.75°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b128ebe00002054 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:58:22 82.76%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b128ebe00018e93 (Nordic TX) (all) (pres) (RX) 2026-12-04T09:58:22 1020.35 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b128ebe00000369 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:58:22 8.73°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b128fea0000204c (Nordic TX) (all) (humi) (RX) 2026-12-04T10:03:22 82.68%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b128fea00018e9a (Nordic TX) (all) (pres) (RX) 2026-12-04T10:03:22 1020.42 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b128fea00000369 (Nordic TX) (all) (temp) (RX) 2026-12-04T10:03:22 8.73°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12911700002043 (Nordic TX) (all) (humi) (RX) 2026-12-04T10:08:23 82.59%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12911700018e98 (Nordic TX) (all) (pres) (RX) 2026-12-04T10:08:23 1020.40 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12911700000366 (Nordic TX) (all) (temp) (RX) 2026-12-04T10:08:23 8.70°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12924400002033 (Nordic TX) (all) (humi) (RX) 2026-12-04T10:13:24 82.43%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12924400018ea2 (Nordic TX) (all) (pres) (RX) 2026-12-04T10:13:24 1020.50 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12924400000361 (Nordic TX) (all) (temp) (RX) 2026-12-04T10:13:24 8.65°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1293710000203a (Nordic TX) (all) (humi) (RX) 2026-12-04T10:18:25 82.50%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12937100018eb0 (Nordic TX) (all) (pres) (RX) 2026-12-04T10:18:25 1020.64 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1293710000035b (Nordic TX) (all) (temp) (RX) 2026-12-04T10:18:25 8.59°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12949d00002052 (Nordic TX) (all) (humi) (RX) 2026-12-04T10:23:25 82.74%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12949d00018eb7 (Nordic TX) (all) (pres) (RX) 2026-12-04T10:23:25 1020.71 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12949d0000035c (Nordic TX) (all) (temp) (RX) 2026-12-04T10:23:25 8.60°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1295ca0000205a (Nordic TX) (all) (humi) (RX) 2026-12-04T10:28:26 82.82%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1295ca00018ec1 (Nordic TX) (all) (pres) (RX) 2026-12-04T10:28:26 1020.81 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1295ca0000035c (Nordic TX) (all) (temp) (RX) 2026-12-04T10:28:26 8.60°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1296f700002050 (Nordic TX) (all) (humi) (RX) 2026-12-04T10:33:27 82.72%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1296f700018ec6 (Nordic TX) (all) (pres) (RX) 2026-12-04T10:33:27 1020.86 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1296f70000035d (Nordic TX) (all) (temp) (RX) 2026-12-04T10:33:27 8.61°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12982300002054 (Nordic TX) (all) (humi) (RX) 2026-12-04T10:38:27 82.76%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12982300018ecb (Nordic TX) (all) (pres) (RX) 2026-12-04T10:38:27 1020.91 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1298230000035b (Nordic TX) (all) (temp) (RX) 2026-12-04T10:38:27 8.59°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12995000002054 (Nordic TX) (all) (humi) (RX) 2026-12-04T10:43:28 82.76%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12995000018ecd (Nordic TX) (all) (pres) (RX) 2026-12-04T10:43:28 1020.93 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1299500000035b (Nordic TX) (all) (temp) (RX) 2026-12-04T10:43:28 8.59°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b129a7d00002050 (Nordic TX) (all) (humi) (RX) 2026-12-04T10:48:29 82.72%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b129a7d00018ed7 (Nordic TX) (all) (pres) (RX) 2026-12-04T10:48:29 1021.03 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b129a7d0000035a (Nordic TX) (all) (temp) (RX) 2026-12-04T10:48:29 8.58°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b129ba90000204e (Nordic TX) (all) (humi) (RX) 2026-12-04T10:53:29 82.70%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b129ba900018edc (Nordic TX) (all) (pres) (RX) 2026-12-04T10:53:29 1021.08 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b129ba90000035b (Nordic TX) (all) (temp) (RX) 2026-12-04T10:53:29 8.59°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b129cd600002051 (Nordic TX) (all) (humi) (RX) 2026-12-04T10:58:30 82.73%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b129cd600018ee3 (Nordic TX) (all) (pres) (RX) 2026-12-04T10:58:30 1021.15 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b129cd600000357 (Nordic TX) (all) (temp) (RX) 2026-12-04T10:58:30 8.55°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b129e030000204f (Nordic TX) (all) (humi) (RX) 2026-12-04T11:03:31 82.71%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b129e0300018ee7 (Nordic TX) (all) (pres) (RX) 2026-12-04T11:03:31 1021.19 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b129e0300000357 (Nordic TX) (all) (temp) (RX) 2026-12-04T11:03:31 8.55°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b129f2f00002054 (Nordic TX) (all) (humi) (RX) 2026-12-04T11:08:31 82.76%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b129f2f00018eec (Nordic TX) (all) (pres) (RX) 2026-12-04T11:08:31 1021.24 hPa
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b129f2f00000356 (Nordic TX) (all) (temp) (RX) 2026-12-04T11:08:31 8.54°C
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12a05c00002057 (Nordic TX) (all) (humi) (RX) 2026-12-04T11:13:32 82.79%
[2026-12-07T15:25:52] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12a05c00018ef0 (Nordic TX) (all) (pres) (RX) 2026-12-04T11:13:32 1021.28 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12a05c00000356 (Nordic TX) (all) (temp) (RX) 2026-12-04T11:13:32 8.54°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12a1890000205a (Nordic TX) (all) (humi) (RX) 2026-12-04T11:18:33 82.82%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12a18900018eef (Nordic TX) (all) (pres) (RX) 2026-12-04T11:18:33 1021.27 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12a18900000354 (Nordic TX) (all) (temp) (RX) 2026-12-04T11:18:33 8.52°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12a2b60000205e (Nordic TX) (all) (humi) (RX) 2026-12-04T11:23:34 82.86%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12a2b600018eee (Nordic TX) (all) (pres) (RX) 2026-12-04T11:23:34 1021.26 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12a2b600000355 (Nordic TX) (all) (temp) (RX) 2026-12-04T11:23:34 8.53°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12a3e200002053 (Nordic TX) (all) (humi) (RX) 2026-12-04T11:28:34 82.75%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12a3e200018ee9 (Nordic TX) (all) (pres) (RX) 2026-12-04T11:28:34 1021.21 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12a3e200000354 (Nordic TX) (all) (temp) (RX) 2026-12-04T11:28:34 8.52°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12a50f0000204c (Nordic TX) (all) (humi) (RX) 2026-12-04T11:33:35 82.68%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12a50f00018ef1 (Nordic TX) (all) (pres) (RX) 2026-12-04T11:33:35 1021.29 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12a50f00000351 (Nordic TX) (all) (temp) (RX) 2026-12-04T11:33:35 8.49°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12a63c00002056 (Nordic TX) (all) (humi) (RX) 2026-12-04T11:38:36 82.78%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12a63c00018eff (Nordic TX) (all) (pres) (RX) 2026-12-04T11:38:36 1021.43 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12a63c0000034e (Nordic TX) (all) (temp) (RX) 2026-12-04T11:38:36 8.46°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12a7680000205c (Nordic TX) (all) (humi) (RX) 2026-12-04T11:43:36 82.84%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12a76800018eff (Nordic TX) (all) (pres) (RX) 2026-12-04T11:43:36 1021.43 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12a7680000034b (Nordic TX) (all) (temp) (RX) 2026-12-04T11:43:36 8.43°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12a8950000204c (Nordic TX) (all) (humi) (RX) 2026-12-04T11:48:37 82.68%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12a89500018efc (Nordic TX) (all) (pres) (RX) 2026-12-04T11:48:37 1021.40 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12a89500000349 (Nordic TX) (all) (temp) (RX) 2026-12-04T11:48:37 8.41°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12a9c20000204d (Nordic TX) (all) (humi) (RX) 2026-12-04T11:53:38 82.69%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12a9c200018f08 (Nordic TX) (all) (pres) (RX) 2026-12-04T11:53:38 1021.52 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12a9c200000342 (Nordic TX) (all) (temp) (RX) 2026-12-04T11:53:38 8.34°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12aaee0000204f (Nordic TX) (all) (humi) (RX) 2026-12-04T11:58:38 82.71%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12aaee00018f0e (Nordic TX) (all) (pres) (RX) 2026-12-04T11:58:38 1021.58 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12aaee0000033e (Nordic TX) (all) (temp) (RX) 2026-12-04T11:58:38 8.30°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ac1b0000204a (Nordic TX) (all) (humi) (RX) 2026-12-04T12:03:39 82.66%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ac1b00018f1d (Nordic TX) (all) (pres) (RX) 2026-12-04T12:03:39 1021.73 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ac1b00000338 (Nordic TX) (all) (temp) (RX) 2026-12-04T12:03:39 8.24°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ad480000205d (Nordic TX) (all) (humi) (RX) 2026-12-04T12:08:40 82.85%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ad4800018f20 (Nordic TX) (all) (pres) (RX) 2026-12-04T12:08:40 1021.76 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ad4800000336 (Nordic TX) (all) (temp) (RX) 2026-12-04T12:08:40 8.22°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ae740000206b (Nordic TX) (all) (humi) (RX) 2026-12-04T12:13:40 82.99%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ae7400018f24 (Nordic TX) (all) (pres) (RX) 2026-12-04T12:13:40 1021.80 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ae7400000335 (Nordic TX) (all) (temp) (RX) 2026-12-04T12:13:40 8.21°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12afa100002072 (Nordic TX) (all) (humi) (RX) 2026-12-04T12:18:41 83.06%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12afa100018f27 (Nordic TX) (all) (pres) (RX) 2026-12-04T12:18:41 1021.83 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12afa100000336 (Nordic TX) (all) (temp) (RX) 2026-12-04T12:18:41 8.22°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12b0ce00002073 (Nordic TX) (all) (humi) (RX) 2026-12-04T12:23:42 83.07%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12b0ce00018f35 (Nordic TX) (all) (pres) (RX) 2026-12-04T12:23:42 1021.97 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12b0ce0000033b (Nordic TX) (all) (temp) (RX) 2026-12-04T12:23:42 8.27°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12b1fb0000207c (Nordic TX) (all) (humi) (RX) 2026-12-04T12:28:43 83.16%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12b1fb00018f38 (Nordic TX) (all) (pres) (RX) 2026-12-04T12:28:43 1022.00 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12b1fb0000033e (Nordic TX) (all) (temp) (RX) 2026-12-04T12:28:43 8.30°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12b32700002079 (Nordic TX) (all) (humi) (RX) 2026-12-04T12:33:43 83.13%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12b32700018f3c (Nordic TX) (all) (pres) (RX) 2026-12-04T12:33:43 1022.04 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12b32700000340 (Nordic TX) (all) (temp) (RX) 2026-12-04T12:33:43 8.32°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12b45400002076 (Nordic TX) (all) (humi) (RX) 2026-12-04T12:38:44 83.10%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12b45400018f44 (Nordic TX) (all) (pres) (RX) 2026-12-04T12:38:44 1022.12 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12b45400000342 (Nordic TX) (all) (temp) (RX) 2026-12-04T12:38:44 8.34°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12b58100002070 (Nordic TX) (all) (humi) (RX) 2026-12-04T12:43:45 83.04%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12b58100018f43 (Nordic TX) (all) (pres) (RX) 2026-12-04T12:43:45 1022.11 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12b58100000342 (Nordic TX) (all) (temp) (RX) 2026-12-04T12:43:45 8.34°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12b6ad00002065 (Nordic TX) (all) (humi) (RX) 2026-12-04T12:48:45 82.93%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12b6ad00018f44 (Nordic TX) (all) (pres) (RX) 2026-12-04T12:48:45 1022.12 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12b6ad0000033f (Nordic TX) (all) (temp) (RX) 2026-12-04T12:48:45 8.31°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12b7da00002072 (Nordic TX) (all) (humi) (RX) 2026-12-04T12:53:46 83.06%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12b7da00018f4c (Nordic TX) (all) (pres) (RX) 2026-12-04T12:53:46 1022.20 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12b7da0000033e (Nordic TX) (all) (temp) (RX) 2026-12-04T12:53:46 8.30°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12b90700002077 (Nordic TX) (all) (humi) (RX) 2026-12-04T12:58:47 83.11%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12b90700018f52 (Nordic TX) (all) (pres) (RX) 2026-12-04T12:58:47 1022.26 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12b90700000340 (Nordic TX) (all) (temp) (RX) 2026-12-04T12:58:47 8.32°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ba3300002071 (Nordic TX) (all) (humi) (RX) 2026-12-04T13:03:47 83.05%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ba3300018f58 (Nordic TX) (all) (pres) (RX) 2026-12-04T13:03:47 1022.32 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ba3300000341 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:03:47 8.33°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12bb6000002074 (Nordic TX) (all) (humi) (RX) 2026-12-04T13:08:48 83.08%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12bb6000018f5e (Nordic TX) (all) (pres) (RX) 2026-12-04T13:08:48 1022.38 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12bb6000000346 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:08:48 8.38°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12bc8d0000207c (Nordic TX) (all) (humi) (RX) 2026-12-04T13:13:49 83.16%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12bc8d00018f63 (Nordic TX) (all) (pres) (RX) 2026-12-04T13:13:49 1022.43 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12bc8d00000349 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:13:49 8.41°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12bdb900002074 (Nordic TX) (all) (humi) (RX) 2026-12-04T13:18:49 83.08%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12bdb900018f64 (Nordic TX) (all) (pres) (RX) 2026-12-04T13:18:49 1022.44 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12bdb90000034d (Nordic TX) (all) (temp) (RX) 2026-12-04T13:18:49 8.45°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12bee600002079 (Nordic TX) (all) (humi) (RX) 2026-12-04T13:23:50 83.13%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12bee600018f68 (Nordic TX) (all) (pres) (RX) 2026-12-04T13:23:50 1022.48 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12bee600000350 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:23:50 8.48°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12c01300002075 (Nordic TX) (all) (humi) (RX) 2026-12-04T13:28:51 83.09%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12c01300018f6a (Nordic TX) (all) (pres) (RX) 2026-12-04T13:28:51 1022.50 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12c01300000354 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:28:51 8.52°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12c14000002066 (Nordic TX) (all) (humi) (RX) 2026-12-04T13:33:52 82.94%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12c14000018f6e (Nordic TX) (all) (pres) (RX) 2026-12-04T13:33:52 1022.54 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12c14000000352 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:33:52 8.50°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12c26c0000206c (Nordic TX) (all) (humi) (RX) 2026-12-04T13:38:52 83.00%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12c26c00018f73 (Nordic TX) (all) (pres) (RX) 2026-12-04T13:38:52 1022.59 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12c26c00000350 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:38:52 8.48°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12c39900002076 (Nordic TX) (all) (humi) (RX) 2026-12-04T13:43:53 83.10%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12c39900018f7b (Nordic TX) (all) (pres) (RX) 2026-12-04T13:43:53 1022.67 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12c39900000350 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:43:53 8.48°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12c4c60000206e (Nordic TX) (all) (humi) (RX) 2026-12-04T13:48:54 83.02%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12c4c600018f7a (Nordic TX) (all) (pres) (RX) 2026-12-04T13:48:54 1022.66 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12c4c600000352 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:48:54 8.50°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12c5f20000206f (Nordic TX) (all) (humi) (RX) 2026-12-04T13:53:54 83.03%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12c5f200018f7e (Nordic TX) (all) (pres) (RX) 2026-12-04T13:53:54 1022.70 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12c5f200000354 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:53:54 8.52°C
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12c71f0000207c (Nordic TX) (all) (humi) (RX) 2026-12-04T13:58:55 83.16%
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12c71f00018f7d (Nordic TX) (all) (pres) (RX) 2026-12-04T13:58:55 1022.69 hPa
[2026-12-07T15:25:53] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12c71f00000358 (Nordic TX) (all) (temp) (RX) 2026-12-04T13:58:55 8.56°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12c84c0000206e (Nordic TX) (all) (humi) (RX) 2026-12-04T14:03:56 83.02%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12c84c00018f84 (Nordic TX) (all) (pres) (RX) 2026-12-04T14:03:56 1022.76 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12c84c0000035b (Nordic TX) (all) (temp) (RX) 2026-12-04T14:03:56 8.59°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12c9780000206d (Nordic TX) (all) (humi) (RX) 2026-12-04T14:08:56 83.01%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12c97800018f87 (Nordic TX) (all) (pres) (RX) 2026-12-04T14:08:56 1022.79 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12c9780000035a (Nordic TX) (all) (temp) (RX) 2026-12-04T14:08:56 8.58°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12caa50000206f (Nordic TX) (all) (humi) (RX) 2026-12-04T14:13:57 83.03%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12caa500018f8d (Nordic TX) (all) (pres) (RX) 2026-12-04T14:13:57 1022.85 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12caa50000035c (Nordic TX) (all) (temp) (RX) 2026-12-04T14:13:57 8.60°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12cbd200002069 (Nordic TX) (all) (humi) (RX) 2026-12-04T14:18:58 82.97%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12cbd200018f8b (Nordic TX) (all) (pres) (RX) 2026-12-04T14:18:58 1022.83 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12cbd200000359 (Nordic TX) (all) (temp) (RX) 2026-12-04T14:18:58 8.57°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ccfe0000206e (Nordic TX) (all) (humi) (RX) 2026-12-04T14:23:58 83.02%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ccfe00018f92 (Nordic TX) (all) (pres) (RX) 2026-12-04T14:23:58 1022.90 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ccfe00000354 (Nordic TX) (all) (temp) (RX) 2026-12-04T14:23:58 8.52°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ce2b00002070 (Nordic TX) (all) (humi) (RX) 2026-12-04T14:28:59 83.04%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ce2b00018f9c (Nordic TX) (all) (pres) (RX) 2026-12-04T14:28:59 1023.00 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ce2b00000350 (Nordic TX) (all) (temp) (RX) 2026-12-04T14:28:59 8.48°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12cf5800002073 (Nordic TX) (all) (humi) (RX) 2026-12-04T14:34:00 83.07%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12cf5800018fa0 (Nordic TX) (all) (pres) (RX) 2026-12-04T14:34:00 1023.04 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12cf580000034c (Nordic TX) (all) (temp) (RX) 2026-12-04T14:34:00 8.44°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12d08400002074 (Nordic TX) (all) (humi) (RX) 2026-12-04T14:39:00 83.08%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12d08400018fa0 (Nordic TX) (all) (pres) (RX) 2026-12-04T14:39:00 1023.04 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12d0840000034a (Nordic TX) (all) (temp) (RX) 2026-12-04T14:39:00 8.42°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12d1b100002076 (Nordic TX) (all) (humi) (RX) 2026-12-04T14:44:01 83.10%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12d1b100018fab (Nordic TX) (all) (pres) (RX) 2026-12-04T14:44:01 1023.15 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12d1b100000347 (Nordic TX) (all) (temp) (RX) 2026-12-04T14:44:01 8.39°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12d2de0000207a (Nordic TX) (all) (humi) (RX) 2026-12-04T14:49:02 83.14%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12d2de00018fac (Nordic TX) (all) (pres) (RX) 2026-12-04T14:49:02 1023.16 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12d2de00000349 (Nordic TX) (all) (temp) (RX) 2026-12-04T14:49:02 8.41°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12d40b0000207b (Nordic TX) (all) (humi) (RX) 2026-12-04T14:54:03 83.15%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12d40b00018fb7 (Nordic TX) (all) (pres) (RX) 2026-12-04T14:54:03 1023.27 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12d40b0000034b (Nordic TX) (all) (temp) (RX) 2026-12-04T14:54:03 8.43°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12d5370000207a (Nordic TX) (all) (humi) (RX) 2026-12-04T14:59:03 83.14%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12d53700018fb9 (Nordic TX) (all) (pres) (RX) 2026-12-04T14:59:03 1023.29 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12d53700000349 (Nordic TX) (all) (temp) (RX) 2026-12-04T14:59:03 8.41°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12d6640000207a (Nordic TX) (all) (humi) (RX) 2026-12-04T15:04:04 83.14%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12d66400018fbe (Nordic TX) (all) (pres) (RX) 2026-12-04T15:04:04 1023.34 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12d66400000347 (Nordic TX) (all) (temp) (RX) 2026-12-04T15:04:04 8.39°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12d7910000207c (Nordic TX) (all) (humi) (RX) 2026-12-04T15:09:05 83.16%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12d79100018fc2 (Nordic TX) (all) (pres) (RX) 2026-12-04T15:09:05 1023.38 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12d79100000349 (Nordic TX) (all) (temp) (RX) 2026-12-04T15:09:05 8.41°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12d8bd00002083 (Nordic TX) (all) (humi) (RX) 2026-12-04T15:14:05 83.23%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12d8bd00018fc6 (Nordic TX) (all) (pres) (RX) 2026-12-04T15:14:05 1023.42 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12d8bd00000349 (Nordic TX) (all) (temp) (RX) 2026-12-04T15:14:05 8.41°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12d9ea00002080 (Nordic TX) (all) (humi) (RX) 2026-12-04T15:19:06 83.20%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12d9ea00018fcb (Nordic TX) (all) (pres) (RX) 2026-12-04T15:19:06 1023.47 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12d9ea00000349 (Nordic TX) (all) (temp) (RX) 2026-12-04T15:19:06 8.41°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12db1700002082 (Nordic TX) (all) (humi) (RX) 2026-12-04T15:24:07 83.22%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12db1700018fd0 (Nordic TX) (all) (pres) (RX) 2026-12-04T15:24:07 1023.52 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12db1700000349 (Nordic TX) (all) (temp) (RX) 2026-12-04T15:24:07 8.41°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12dc4300002085 (Nordic TX) (all) (humi) (RX) 2026-12-04T15:29:07 83.25%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12dc4300018fd0 (Nordic TX) (all) (pres) (RX) 2026-12-04T15:29:07 1023.52 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12dc430000034d (Nordic TX) (all) (temp) (RX) 2026-12-04T15:29:07 8.45°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12dd7000002081 (Nordic TX) (all) (humi) (RX) 2026-12-04T15:34:08 83.21%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12dd7000018fd8 (Nordic TX) (all) (pres) (RX) 2026-12-04T15:34:08 1023.60 hPa
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12dd700000034d (Nordic TX) (all) (temp) (RX) 2026-12-04T15:34:08 8.45°C
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12de9d0000207b (Nordic TX) (all) (humi) (RX) 2026-12-04T15:39:09 83.15%
[2026-12-07T15:25:54] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12de9d00018fdb (Nordic TX) (all) (pres) (RX) 2026-12-04T15:39:09 1023.63 hPa
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12de9d0000034f (Nordic TX) (all) (temp) (RX) 2026-12-04T15:39:09 8.47°C
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12dfc90000207c (Nordic TX) (all) (humi) (RX) 2026-12-04T15:44:09 83.16%
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12dfc900018fe1 (Nordic TX) (all) (pres) (RX) 2026-12-04T15:44:09 1023.69 hPa
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12dfc90000034f (Nordic TX) (all) (temp) (RX) 2026-12-04T15:44:09 8.47°C
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12e0f600002079 (Nordic TX) (all) (humi) (RX) 2026-12-04T15:49:10 83.13%
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12e0f600018fe9 (Nordic TX) (all) (pres) (RX) 2026-12-04T15:49:10 1023.77 hPa
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12e0f600000353 (Nordic TX) (all) (temp) (RX) 2026-12-04T15:49:10 8.51°C
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12e22300002081 (Nordic TX) (all) (humi) (RX) 2026-12-04T15:54:11 83.21%
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12e22300018fec (Nordic TX) (all) (pres) (RX) 2026-12-04T15:54:11 1023.80 hPa
[2026-12-07T15:25:55] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12e22300000353 (Nordic TX) (all) (temp) (RX) 2026-12-04T15:54:11 8.51°C
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12e35000002089 (Nordic TX) (all) (humi) (RX) 2026-12-04T15:59:12 83.29%
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12e35000018fee (Nordic TX) (all) (pres) (RX) 2026-12-04T15:59:12 1023.82 hPa
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12e35000000357 (Nordic TX) (all) (temp) (RX) 2026-12-04T15:59:12 8.55°C
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12e47c00002081 (Nordic TX) (all) (humi) (RX) 2026-12-04T16:04:12 83.21%
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12e47c00018ff9 (Nordic TX) (all) (pres) (RX) 2026-12-04T16:04:12 1023.93 hPa
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12e47c00000357 (Nordic TX) (all) (temp) (RX) 2026-12-04T16:04:12 8.55°C
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12e5a90000208e (Nordic TX) (all) (humi) (RX) 2026-12-04T16:09:13 83.34%
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12e5a90001900a (Nordic TX) (all) (pres) (RX) 2026-12-04T16:09:13 1024.10 hPa
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12e5a90000035e (Nordic TX) (all) (temp) (RX) 2026-12-04T16:09:13 8.62°C
[2026-12-07T15:25:56] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12e6d60000209c (Nordic TX) (all) (humi) (RX) 2026-12-04T16:14:14 83.48%
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12e6d600019017 (Nordic TX) (all) (pres) (RX) 2026-12-04T16:14:14 1024.23 hPa
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12e6d600000366 (Nordic TX) (all) (temp) (RX) 2026-12-04T16:14:14 8.70°C
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12e80200002096 (Nordic TX) (all) (humi) (RX) 2026-12-04T16:19:14 83.42%
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12e8020001901d (Nordic TX) (all) (pres) (RX) 2026-12-04T16:19:14 1024.29 hPa
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12e80200000370 (Nordic TX) (all) (temp) (RX) 2026-12-04T16:19:14 8.80°C
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12e92f00002095 (Nordic TX) (all) (humi) (RX) 2026-12-04T16:24:15 83.41%
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12e92f00019028 (Nordic TX) (all) (pres) (RX) 2026-12-04T16:24:15 1024.40 hPa
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12e92f00000378 (Nordic TX) (all) (temp) (RX) 2026-12-04T16:24:15 8.88°C
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ea5c00002088 (Nordic TX) (all) (humi) (RX) 2026-12-04T16:29:16 83.28%
[2026-12-07T15:25:57] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ea5c00019030 (Nordic TX) (all) (pres) (RX) 2026-12-04T16:29:16 1024.48 hPa
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ea5c0000037c (Nordic TX) (all) (temp) (RX) 2026-12-04T16:29:16 8.92°C
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12eb880000208b (Nordic TX) (all) (humi) (RX) 2026-12-04T16:34:16 83.31%
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12eb8800019034 (Nordic TX) (all) (pres) (RX) 2026-12-04T16:34:16 1024.52 hPa
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12eb8800000381 (Nordic TX) (all) (temp) (RX) 2026-12-04T16:34:16 8.97°C
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ecb50000208d (Nordic TX) (all) (humi) (RX) 2026-12-04T16:39:17 83.33%
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ecb50001903c (Nordic TX) (all) (pres) (RX) 2026-12-04T16:39:17 1024.60 hPa
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ecb50000038a (Nordic TX) (all) (temp) (RX) 2026-12-04T16:39:17 9.06°C
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ede200002089 (Nordic TX) (all) (humi) (RX) 2026-12-04T16:44:18 83.29%
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ede200019040 (Nordic TX) (all) (pres) (RX) 2026-12-04T16:44:18 1024.64 hPa
[2026-12-07T15:25:58] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ede200000394 (Nordic TX) (all) (temp) (RX) 2026-12-04T16:44:18 9.16°C
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ef0e00002090 (Nordic TX) (all) (humi) (RX) 2026-12-04T16:49:18 83.36%
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ef0e00019046 (Nordic TX) (all) (pres) (RX) 2026-12-04T16:49:18 1024.70 hPa
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ef0e000003a0 (Nordic TX) (all) (temp) (RX) 2026-12-04T16:49:18 9.28°C
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12f03b00002085 (Nordic TX) (all) (humi) (RX) 2026-12-04T16:54:19 83.25%
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12f03b00019045 (Nordic TX) (all) (pres) (RX) 2026-12-04T16:54:19 1024.69 hPa
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12f03b000003ac (Nordic TX) (all) (temp) (RX) 2026-12-04T16:54:19 9.40°C
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12f16800002070 (Nordic TX) (all) (humi) (RX) 2026-12-04T16:59:20 83.04%
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12f1680001904a (Nordic TX) (all) (pres) (RX) 2026-12-04T16:59:20 1024.74 hPa
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12f168000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-04T16:59:20 9.52°C
[2026-12-07T15:25:59] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12f29500002074 (Nordic TX) (all) (humi) (RX) 2026-12-04T17:04:21 83.08%
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12f2950001904e (Nordic TX) (all) (pres) (RX) 2026-12-04T17:04:21 1024.78 hPa
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12f295000003c3 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:04:21 9.63°C
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12f3c10000205c (Nordic TX) (all) (humi) (RX) 2026-12-04T17:09:21 82.84%
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12f3c100019053 (Nordic TX) (all) (pres) (RX) 2026-12-04T17:09:21 1024.83 hPa
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12f3c1000003d0 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:09:21 9.76°C
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12f4ee0000204d (Nordic TX) (all) (humi) (RX) 2026-12-04T17:14:22 82.69%
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12f4ee00019054 (Nordic TX) (all) (pres) (RX) 2026-12-04T17:14:22 1024.84 hPa
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12f4ee000003d7 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:14:22 9.83°C
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12f61b0000204b (Nordic TX) (all) (humi) (RX) 2026-12-04T17:19:23 82.67%
[2026-12-07T15:26:00] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12f61b0001905e (Nordic TX) (all) (pres) (RX) 2026-12-04T17:19:23 1024.94 hPa
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12f61b000003df (Nordic TX) (all) (temp) (RX) 2026-12-04T17:19:23 9.91°C
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12f7470000201f (Nordic TX) (all) (humi) (RX) 2026-12-04T17:24:23 82.23%
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12f74700019063 (Nordic TX) (all) (pres) (RX) 2026-12-04T17:24:23 1024.99 hPa
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12f747000003e3 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:24:23 9.95°C
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12f87400002025 (Nordic TX) (all) (humi) (RX) 2026-12-04T17:29:24 82.29%
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12f87400019068 (Nordic TX) (all) (pres) (RX) 2026-12-04T17:29:24 1025.04 hPa
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12f874000003ec (Nordic TX) (all) (temp) (RX) 2026-12-04T17:29:24 10.04°C
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12f9a100002022 (Nordic TX) (all) (humi) (RX) 2026-12-04T17:34:25 82.26%
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12f9a10001906e (Nordic TX) (all) (pres) (RX) 2026-12-04T17:34:25 1025.10 hPa
[2026-12-07T15:26:01] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12f9a1000003f3 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:34:25 10.11°C
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12facd0000200c (Nordic TX) (all) (humi) (RX) 2026-12-04T17:39:25 82.04%
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12facd00019075 (Nordic TX) (all) (pres) (RX) 2026-12-04T17:39:25 1025.17 hPa
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12facd000003f8 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:39:25 10.16°C
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12fbfa00001ff1 (Nordic TX) (all) (humi) (RX) 2026-12-04T17:44:26 81.77%
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12fbfa0001907f (Nordic TX) (all) (pres) (RX) 2026-12-04T17:44:26 1025.27 hPa
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12fbfa000003f9 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:44:26 10.17°C
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12fd2700001fe7 (Nordic TX) (all) (humi) (RX) 2026-12-04T17:49:27 81.67%
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12fd2700019071 (Nordic TX) (all) (pres) (RX) 2026-12-04T17:49:27 1025.13 hPa
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12fd27000003f5 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:49:27 10.13°C
[2026-12-07T15:26:02] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12fe5300001fec (Nordic TX) (all) (humi) (RX) 2026-12-04T17:54:27 81.72%
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12fe5300019072 (Nordic TX) (all) (pres) (RX) 2026-12-04T17:54:27 1025.14 hPa
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12fe53000003f5 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:54:27 10.13°C
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12ff8000001fd9 (Nordic TX) (all) (humi) (RX) 2026-12-04T17:59:28 81.53%
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12ff8000019072 (Nordic TX) (all) (pres) (RX) 2026-12-04T17:59:28 1025.14 hPa
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12ff80000003f8 (Nordic TX) (all) (temp) (RX) 2026-12-04T17:59:28 10.16°C
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1300ad00001fd8 (Nordic TX) (all) (humi) (RX) 2026-12-04T18:04:29 81.52%
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1300ad00019080 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:04:29 1025.28 hPa
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1300ad000003fd (Nordic TX) (all) (temp) (RX) 2026-12-04T18:04:29 10.21°C
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1301da00001fea (Nordic TX) (all) (humi) (RX) 2026-12-04T18:09:30 81.70%
[2026-12-07T15:26:03] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1301da00019074 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:09:30 1025.16 hPa
[2026-12-07T15:26:04] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1301da000003ff (Nordic TX) (all) (temp) (RX) 2026-12-04T18:09:30 10.23°C
[2026-12-07T15:26:04] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13030600001fd2 (Nordic TX) (all) (humi) (RX) 2026-12-04T18:14:30 81.46%
[2026-12-07T15:26:04] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13030600019078 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:14:30 1025.20 hPa
[2026-12-07T15:26:04] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1303060000040b (Nordic TX) (all) (temp) (RX) 2026-12-04T18:14:30 10.35°C
[2026-12-07T15:26:04] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13043300001fc7 (Nordic TX) (all) (humi) (RX) 2026-12-04T18:19:31 81.35%
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1304330001907e (Nordic TX) (all) (pres) (RX) 2026-12-04T18:19:31 1025.26 hPa
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1304330000041f (Nordic TX) (all) (temp) (RX) 2026-12-04T18:19:31 10.55°C
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13056000001f84 (Nordic TX) (all) (humi) (RX) 2026-12-04T18:24:32 80.68%
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13056000019085 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:24:32 1025.33 hPa
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13056000000428 (Nordic TX) (all) (temp) (RX) 2026-12-04T18:24:32 10.64°C
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13068c00001f6c (Nordic TX) (all) (humi) (RX) 2026-12-04T18:29:32 80.44%
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13068c0001908a (Nordic TX) (all) (pres) (RX) 2026-12-04T18:29:32 1025.38 hPa
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13068c00000427 (Nordic TX) (all) (temp) (RX) 2026-12-04T18:29:32 10.63°C
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1307b900001f61 (Nordic TX) (all) (humi) (RX) 2026-12-04T18:34:33 80.33%
[2026-12-07T15:26:05] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1307b900019089 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:34:33 1025.37 hPa
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1307b900000427 (Nordic TX) (all) (temp) (RX) 2026-12-04T18:34:33 10.63°C
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1308e600001f66 (Nordic TX) (all) (humi) (RX) 2026-12-04T18:39:34 80.38%
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1308e600019086 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:39:34 1025.34 hPa
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1308e60000041f (Nordic TX) (all) (temp) (RX) 2026-12-04T18:39:34 10.55°C
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b130a1200001f59 (Nordic TX) (all) (humi) (RX) 2026-12-04T18:44:34 80.25%
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b130a1200019084 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:44:34 1025.32 hPa
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b130a1200000418 (Nordic TX) (all) (temp) (RX) 2026-12-04T18:44:34 10.48°C
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b130b3f00001f53 (Nordic TX) (all) (humi) (RX) 2026-12-04T18:49:35 80.19%
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b130b3f00019088 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:49:35 1025.36 hPa
[2026-12-07T15:26:06] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b130b3f00000414 (Nordic TX) (all) (temp) (RX) 2026-12-04T18:49:35 10.44°C
[2026-12-07T15:26:07] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b130c6c00001f4b (Nordic TX) (all) (humi) (RX) 2026-12-04T18:54:36 80.11%
[2026-12-07T15:26:07] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b130c6c00019082 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:54:36 1025.30 hPa
[2026-12-07T15:26:07] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b130c6c00000413 (Nordic TX) (all) (temp) (RX) 2026-12-04T18:54:36 10.43°C
[2026-12-07T15:26:07] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b130d9800001f40 (Nordic TX) (all) (humi) (RX) 2026-12-04T18:59:36 80.00%
[2026-12-07T15:26:07] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b130d9800019080 (Nordic TX) (all) (pres) (RX) 2026-12-04T18:59:36 1025.28 hPa
[2026-12-07T15:26:07] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b130d9800000410 (Nordic TX) (all) (temp) (RX) 2026-12-04T18:59:36 10.40°C
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b130ec500001f54 (Nordic TX) (all) (humi) (RX) 2026-12-04T19:04:37 80.20%
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b130ec500019075 (Nordic TX) (all) (pres) (RX) 2026-12-04T19:04:37 1025.17 hPa
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b130ec50000040c (Nordic TX) (all) (temp) (RX) 2026-12-04T19:04:37 10.36°C
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b130ff200001f50 (Nordic TX) (all) (humi) (RX) 2026-12-04T19:09:38 80.16%
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b130ff200019075 (Nordic TX) (all) (pres) (RX) 2026-12-04T19:09:38 1025.17 hPa
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b130ff20000040a (Nordic TX) (all) (temp) (RX) 2026-12-04T19:09:38 10.34°C
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13111e00001f3a (Nordic TX) (all) (humi) (RX) 2026-12-04T19:14:38 79.94%
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13111e00019077 (Nordic TX) (all) (pres) (RX) 2026-12-04T19:14:38 1025.19 hPa
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13111e00000406 (Nordic TX) (all) (temp) (RX) 2026-12-04T19:14:38 10.30°C
[2026-12-07T15:26:08] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13124b00001f49 (Nordic TX) (all) (humi) (RX) 2026-12-04T19:19:39 80.09%
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13124b00019074 (Nordic TX) (all) (pres) (RX) 2026-12-04T19:19:39 1025.16 hPa
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13124b00000407 (Nordic TX) (all) (temp) (RX) 2026-12-04T19:19:39 10.31°C
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13137800001f30 (Nordic TX) (all) (humi) (RX) 2026-12-04T19:24:40 79.84%
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1313780001907f (Nordic TX) (all) (pres) (RX) 2026-12-04T19:24:40 1025.27 hPa
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13137800000409 (Nordic TX) (all) (temp) (RX) 2026-12-04T19:24:40 10.33°C
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1314a500001f38 (Nordic TX) (all) (humi) (RX) 2026-12-04T19:29:41 79.92%
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1314a50001907e (Nordic TX) (all) (pres) (RX) 2026-12-04T19:29:41 1025.26 hPa
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1314a50000040a (Nordic TX) (all) (temp) (RX) 2026-12-04T19:29:41 10.34°C
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1315d100001f44 (Nordic TX) (all) (humi) (RX) 2026-12-04T19:34:41 80.04%
[2026-12-07T15:26:09] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1315d10001907d (Nordic TX) (all) (pres) (RX) 2026-12-04T19:34:41 1025.25 hPa
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1315d10000040c (Nordic TX) (all) (temp) (RX) 2026-12-04T19:34:41 10.36°C
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1316fe00001f41 (Nordic TX) (all) (humi) (RX) 2026-12-04T19:39:42 80.01%
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1316fe00019078 (Nordic TX) (all) (pres) (RX) 2026-12-04T19:39:42 1025.20 hPa
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1316fe00000411 (Nordic TX) (all) (temp) (RX) 2026-12-04T19:39:42 10.41°C
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13182b00001f57 (Nordic TX) (all) (humi) (RX) 2026-12-04T19:44:43 80.23%
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13182b00019074 (Nordic TX) (all) (pres) (RX) 2026-12-04T19:44:43 1025.16 hPa
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13182b0000041d (Nordic TX) (all) (temp) (RX) 2026-12-04T19:44:43 10.53°C
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13195700001f6c (Nordic TX) (all) (humi) (RX) 2026-12-04T19:49:43 80.44%
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1319570001907a (Nordic TX) (all) (pres) (RX) 2026-12-04T19:49:43 1025.22 hPa
[2026-12-07T15:26:10] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1319570000042c (Nordic TX) (all) (temp) (RX) 2026-12-04T19:49:43 10.68°C
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b131a8400001f6a (Nordic TX) (all) (humi) (RX) 2026-12-04T19:54:44 80.42%
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b131a8400019079 (Nordic TX) (all) (pres) (RX) 2026-12-04T19:54:44 1025.21 hPa
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b131a840000043c (Nordic TX) (all) (temp) (RX) 2026-12-04T19:54:44 10.84°C
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b131bb100001f6a (Nordic TX) (all) (humi) (RX) 2026-12-04T19:59:45 80.42%
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b131bb100019078 (Nordic TX) (all) (pres) (RX) 2026-12-04T19:59:45 1025.20 hPa
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b131bb10000044e (Nordic TX) (all) (temp) (RX) 2026-12-04T19:59:45 11.02°C
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b131cdd00001f5f (Nordic TX) (all) (humi) (RX) 2026-12-04T20:04:45 80.31%
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b131cdd0001906e (Nordic TX) (all) (pres) (RX) 2026-12-04T20:04:45 1025.10 hPa
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b131cdd0000045d (Nordic TX) (all) (temp) (RX) 2026-12-04T20:04:45 11.17°C
[2026-12-07T15:26:11] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b131e0a00001f4d (Nordic TX) (all) (humi) (RX) 2026-12-04T20:09:46 80.13%
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b131e0a0001906a (Nordic TX) (all) (pres) (RX) 2026-12-04T20:09:46 1025.06 hPa
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b131e0a00000473 (Nordic TX) (all) (temp) (RX) 2026-12-04T20:09:46 11.39°C
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b131f3700001f3c (Nordic TX) (all) (humi) (RX) 2026-12-04T20:14:47 79.96%
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b131f370001906e (Nordic TX) (all) (pres) (RX) 2026-12-04T20:14:47 1025.10 hPa
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b131f3700000493 (Nordic TX) (all) (temp) (RX) 2026-12-04T20:14:47 11.71°C
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13206300001ef6 (Nordic TX) (all) (humi) (RX) 2026-12-04T20:19:47 79.26%
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13206300019072 (Nordic TX) (all) (pres) (RX) 2026-12-04T20:19:47 1025.14 hPa
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132063000004ae (Nordic TX) (all) (temp) (RX) 2026-12-04T20:19:47 11.98°C
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13219000001eae (Nordic TX) (all) (humi) (RX) 2026-12-04T20:24:48 78.54%
[2026-12-07T15:26:12] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13219000019077 (Nordic TX) (all) (pres) (RX) 2026-12-04T20:24:48 1025.19 hPa
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132190000004c4 (Nordic TX) (all) (temp) (RX) 2026-12-04T20:24:48 12.20°C
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1322bd00001e52 (Nordic TX) (all) (humi) (RX) 2026-12-04T20:29:49 77.62%
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1322bd0001907b (Nordic TX) (all) (pres) (RX) 2026-12-04T20:29:49 1025.23 hPa
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1322bd000004d3 (Nordic TX) (all) (temp) (RX) 2026-12-04T20:29:49 12.35°C
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1323ea00001e18 (Nordic TX) (all) (humi) (RX) 2026-12-04T20:34:50 77.04%
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1323ea00019083 (Nordic TX) (all) (pres) (RX) 2026-12-04T20:34:50 1025.31 hPa
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1323ea000004d9 (Nordic TX) (all) (temp) (RX) 2026-12-04T20:34:50 12.41°C
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13251600001e33 (Nordic TX) (all) (humi) (RX) 2026-12-04T20:39:50 77.31%
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13251600019080 (Nordic TX) (all) (pres) (RX) 2026-12-04T20:39:50 1025.28 hPa
[2026-12-07T15:26:13] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132516000004e3 (Nordic TX) (all) (temp) (RX) 2026-12-04T20:39:50 12.51°C
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13264300001dc3 (Nordic TX) (all) (humi) (RX) 2026-12-04T20:44:51 76.19%
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1326430001908a (Nordic TX) (all) (pres) (RX) 2026-12-04T20:44:51 1025.38 hPa
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132643000004ef (Nordic TX) (all) (temp) (RX) 2026-12-04T20:44:51 12.63°C
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13277000001db4 (Nordic TX) (all) (humi) (RX) 2026-12-04T20:49:52 76.04%
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13277000019085 (Nordic TX) (all) (pres) (RX) 2026-12-04T20:49:52 1025.33 hPa
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132770000004f9 (Nordic TX) (all) (temp) (RX) 2026-12-04T20:49:52 12.73°C
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13289c00001da9 (Nordic TX) (all) (humi) (RX) 2026-12-04T20:54:52 75.93%
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13289c00019087 (Nordic TX) (all) (pres) (RX) 2026-12-04T20:54:52 1025.35 hPa
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13289c00000507 (Nordic TX) (all) (temp) (RX) 2026-12-04T20:54:52 12.87°C
[2026-12-07T15:26:14] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1329c900001d51 (Nordic TX) (all) (humi) (RX) 2026-12-04T20:59:53 75.05%
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1329c900019089 (Nordic TX) (all) (pres) (RX) 2026-12-04T20:59:53 1025.37 hPa
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1329c900000510 (Nordic TX) (all) (temp) (RX) 2026-12-04T20:59:53 12.96°C
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b132af600001d45 (Nordic TX) (all) (humi) (RX) 2026-12-04T21:04:54 74.93%
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b132af600019091 (Nordic TX) (all) (pres) (RX) 2026-12-04T21:04:54 1025.45 hPa
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132af600000514 (Nordic TX) (all) (temp) (RX) 2026-12-04T21:04:54 13.00°C
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b132c2200001d1f (Nordic TX) (all) (humi) (RX) 2026-12-04T21:09:54 74.55%
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b132c2200019091 (Nordic TX) (all) (pres) (RX) 2026-12-04T21:09:54 1025.45 hPa
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132c2200000519 (Nordic TX) (all) (temp) (RX) 2026-12-04T21:09:54 13.05°C
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b132d4f00001cf8 (Nordic TX) (all) (humi) (RX) 2026-12-04T21:14:55 74.16%
[2026-12-07T15:26:15] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b132d4f00019093 (Nordic TX) (all) (pres) (RX) 2026-12-04T21:14:55 1025.47 hPa
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132d4f0000051d (Nordic TX) (all) (temp) (RX) 2026-12-04T21:14:55 13.09°C
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b132e7c00001cfd (Nordic TX) (all) (humi) (RX) 2026-12-04T21:19:56 74.21%
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b132e7c00019094 (Nordic TX) (all) (pres) (RX) 2026-12-04T21:19:56 1025.48 hPa
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132e7c0000052a (Nordic TX) (all) (temp) (RX) 2026-12-04T21:19:56 13.22°C
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b132fa800001cf7 (Nordic TX) (all) (humi) (RX) 2026-12-04T21:24:56 74.15%
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b132fa80001908e (Nordic TX) (all) (pres) (RX) 2026-12-04T21:24:56 1025.42 hPa
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b132fa800000536 (Nordic TX) (all) (temp) (RX) 2026-12-04T21:24:56 13.34°C
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1330d500001c95 (Nordic TX) (all) (humi) (RX) 2026-12-04T21:29:57 73.17%
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1330d50001908d (Nordic TX) (all) (pres) (RX) 2026-12-04T21:29:57 1025.41 hPa
[2026-12-07T15:26:16] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1330d500000540 (Nordic TX) (all) (temp) (RX) 2026-12-04T21:29:57 13.44°C
[2026-12-07T15:26:17] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13320200001c72 (Nordic TX) (all) (humi) (RX) 2026-12-04T21:34:58 72.82%
[2026-12-07T15:26:17] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13320200019092 (Nordic TX) (all) (pres) (RX) 2026-12-04T21:34:58 1025.46 hPa
[2026-12-07T15:26:17] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1332020000053b (Nordic TX) (all) (temp) (RX) 2026-12-04T21:34:58 13.39°C
[2026-12-07T15:26:17] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13332f00001c44 (Nordic TX) (all) (humi) (RX) 2026-12-04T21:39:59 72.36%
[2026-12-07T15:26:17] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13332f00019094 (Nordic TX) (all) (pres) (RX) 2026-12-04T21:39:59 1025.48 hPa
[2026-12-07T15:26:17] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13332f00000533 (Nordic TX) (all) (temp) (RX) 2026-12-04T21:39:59 13.31°C
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13345b00001c52 (Nordic TX) (all) (humi) (RX) 2026-12-04T21:44:59 72.50%
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13345b0001909a (Nordic TX) (all) (pres) (RX) 2026-12-04T21:44:59 1025.54 hPa
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13345b00000524 (Nordic TX) (all) (temp) (RX) 2026-12-04T21:44:59 13.16°C
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13358800001c59 (Nordic TX) (all) (humi) (RX) 2026-12-04T21:50:00 72.57%
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13358800019090 (Nordic TX) (all) (pres) (RX) 2026-12-04T21:50:00 1025.44 hPa
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13358800000516 (Nordic TX) (all) (temp) (RX) 2026-12-04T21:50:00 13.02°C
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1336b500001c4b (Nordic TX) (all) (humi) (RX) 2026-12-04T21:55:01 72.43%
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1336b50001908e (Nordic TX) (all) (pres) (RX) 2026-12-04T21:55:01 1025.42 hPa
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1336b50000050f (Nordic TX) (all) (temp) (RX) 2026-12-04T21:55:01 12.95°C
[2026-12-07T15:26:18] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1337e100001c36 (Nordic TX) (all) (humi) (RX) 2026-12-04T22:00:01 72.22%
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1337e100019093 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:00:01 1025.47 hPa
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1337e100000504 (Nordic TX) (all) (temp) (RX) 2026-12-04T22:00:01 12.84°C
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13390e00001c12 (Nordic TX) (all) (humi) (RX) 2026-12-04T22:05:02 71.86%
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13390e00019096 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:05:02 1025.50 hPa
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13390e000004fa (Nordic TX) (all) (temp) (RX) 2026-12-04T22:05:02 12.74°C
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b133a3b00001c21 (Nordic TX) (all) (humi) (RX) 2026-12-04T22:10:03 72.01%
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b133a3b00019096 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:10:03 1025.50 hPa
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b133a3b000004ec (Nordic TX) (all) (temp) (RX) 2026-12-04T22:10:03 12.60°C
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b133b6700001c25 (Nordic TX) (all) (humi) (RX) 2026-12-04T22:15:03 72.05%
[2026-12-07T15:26:19] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b133b6700019093 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:15:03 1025.47 hPa
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b133b67000004e4 (Nordic TX) (all) (temp) (RX) 2026-12-04T22:15:03 12.52°C
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b133c9400001c2b (Nordic TX) (all) (humi) (RX) 2026-12-04T22:20:04 72.11%
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b133c9400019091 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:20:04 1025.45 hPa
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b133c94000004df (Nordic TX) (all) (temp) (RX) 2026-12-04T22:20:04 12.47°C
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b133dc100001c34 (Nordic TX) (all) (humi) (RX) 2026-12-04T22:25:05 72.20%
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b133dc10001909e (Nordic TX) (all) (pres) (RX) 2026-12-04T22:25:05 1025.58 hPa
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b133dc1000004d8 (Nordic TX) (all) (temp) (RX) 2026-12-04T22:25:05 12.40°C
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b133eef00001c35 (Nordic TX) (all) (humi) (RX) 2026-12-04T22:30:07 72.21%
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b133eef0001909f (Nordic TX) (all) (pres) (RX) 2026-12-04T22:30:07 1025.59 hPa
[2026-12-07T15:26:20] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b133eef000004cf (Nordic TX) (all) (temp) (RX) 2026-12-04T22:30:07 12.31°C
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13401b00001c46 (Nordic TX) (all) (humi) (RX) 2026-12-04T22:35:07 72.38%
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13401b000190a4 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:35:07 1025.64 hPa
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13401b000004c7 (Nordic TX) (all) (temp) (RX) 2026-12-04T22:35:07 12.23°C
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13414800001c4d (Nordic TX) (all) (humi) (RX) 2026-12-04T22:40:08 72.45%
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b134148000190a7 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:40:08 1025.67 hPa
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134148000004bd (Nordic TX) (all) (temp) (RX) 2026-12-04T22:40:08 12.13°C
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13427500001c55 (Nordic TX) (all) (humi) (RX) 2026-12-04T22:45:09 72.53%
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13427500019097 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:45:09 1025.51 hPa
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134275000004b5 (Nordic TX) (all) (temp) (RX) 2026-12-04T22:45:09 12.05°C
[2026-12-07T15:26:21] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1343a100001c62 (Nordic TX) (all) (humi) (RX) 2026-12-04T22:50:09 72.66%
[2026-12-07T15:26:22] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1343a100019093 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:50:09 1025.47 hPa
[2026-12-07T15:26:22] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1343a1000004ae (Nordic TX) (all) (temp) (RX) 2026-12-04T22:50:09 11.98°C
[2026-12-07T15:26:22] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1344ce00001c5a (Nordic TX) (all) (humi) (RX) 2026-12-04T22:55:10 72.58%
[2026-12-07T15:26:22] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1344ce00019099 (Nordic TX) (all) (pres) (RX) 2026-12-04T22:55:10 1025.53 hPa
[2026-12-07T15:26:22] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1344ce000004ab (Nordic TX) (all) (temp) (RX) 2026-12-04T22:55:10 11.95°C
[2026-12-07T15:26:23] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1345fb00001c51 (Nordic TX) (all) (humi) (RX) 2026-12-04T23:00:11 72.49%
[2026-12-07T15:26:23] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1345fb0001909e (Nordic TX) (all) (pres) (RX) 2026-12-04T23:00:11 1025.58 hPa
[2026-12-07T15:26:23] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1345fb000004aa (Nordic TX) (all) (temp) (RX) 2026-12-04T23:00:11 11.94°C
[2026-12-07T15:26:23] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13472700001c53 (Nordic TX) (all) (humi) (RX) 2026-12-04T23:05:11 72.51%
[2026-12-07T15:26:23] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1347270001909b (Nordic TX) (all) (pres) (RX) 2026-12-04T23:05:11 1025.55 hPa
[2026-12-07T15:26:23] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134727000004a8 (Nordic TX) (all) (temp) (RX) 2026-12-04T23:05:11 11.92°C
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13485400001c51 (Nordic TX) (all) (humi) (RX) 2026-12-04T23:10:12 72.49%
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1348540001909c (Nordic TX) (all) (pres) (RX) 2026-12-04T23:10:12 1025.56 hPa
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134854000004a8 (Nordic TX) (all) (temp) (RX) 2026-12-04T23:10:12 11.92°C
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13498100001c57 (Nordic TX) (all) (humi) (RX) 2026-12-04T23:15:13 72.55%
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1349810001909e (Nordic TX) (all) (pres) (RX) 2026-12-04T23:15:13 1025.58 hPa
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134981000004a5 (Nordic TX) (all) (temp) (RX) 2026-12-04T23:15:13 11.89°C
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b134aae00001c5f (Nordic TX) (all) (humi) (RX) 2026-12-04T23:20:14 72.63%
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b134aae000190a8 (Nordic TX) (all) (pres) (RX) 2026-12-04T23:20:14 1025.68 hPa
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134aae0000049b (Nordic TX) (all) (temp) (RX) 2026-12-04T23:20:14 11.79°C
[2026-12-07T15:26:24] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b134bda00001c6e (Nordic TX) (all) (humi) (RX) 2026-12-04T23:25:14 72.78%
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b134bda000190ac (Nordic TX) (all) (pres) (RX) 2026-12-04T23:25:14 1025.72 hPa
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134bda00000491 (Nordic TX) (all) (temp) (RX) 2026-12-04T23:25:14 11.69°C
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b134d0700001c76 (Nordic TX) (all) (humi) (RX) 2026-12-04T23:30:15 72.86%
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b134d07000190b0 (Nordic TX) (all) (pres) (RX) 2026-12-04T23:30:15 1025.76 hPa
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134d0700000486 (Nordic TX) (all) (temp) (RX) 2026-12-04T23:30:15 11.58°C
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b134e3400001c86 (Nordic TX) (all) (humi) (RX) 2026-12-04T23:35:16 73.02%
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b134e34000190b0 (Nordic TX) (all) (pres) (RX) 2026-12-04T23:35:16 1025.76 hPa
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134e340000047a (Nordic TX) (all) (temp) (RX) 2026-12-04T23:35:16 11.46°C
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b134f6000001ca2 (Nordic TX) (all) (humi) (RX) 2026-12-04T23:40:16 73.30%
[2026-12-07T15:26:25] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b134f60000190a9 (Nordic TX) (all) (pres) (RX) 2026-12-04T23:40:16 1025.69 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b134f600000046d (Nordic TX) (all) (temp) (RX) 2026-12-04T23:40:16 11.33°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13508d00001cc0 (Nordic TX) (all) (humi) (RX) 2026-12-04T23:45:17 73.60%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13508d000190b9 (Nordic TX) (all) (pres) (RX) 2026-12-04T23:45:17 1025.85 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13508d0000046a (Nordic TX) (all) (temp) (RX) 2026-12-04T23:45:17 11.30°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1351ba00001cbb (Nordic TX) (all) (humi) (RX) 2026-12-04T23:50:18 73.55%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1351ba000190bf (Nordic TX) (all) (pres) (RX) 2026-12-04T23:50:18 1025.91 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1351ba0000045e (Nordic TX) (all) (temp) (RX) 2026-12-04T23:50:18 11.18°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1352e600001cdb (Nordic TX) (all) (humi) (RX) 2026-12-04T23:55:18 73.87%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1352e6000190c7 (Nordic TX) (all) (pres) (RX) 2026-12-04T23:55:18 1025.99 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1352e60000044f (Nordic TX) (all) (temp) (RX) 2026-12-04T23:55:18 11.03°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13541300001cf8 (Nordic TX) (all) (humi) (RX) 2026-12-05T00:00:19 74.16%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b135413000190d1 (Nordic TX) (all) (pres) (RX) 2026-12-05T00:00:19 1026.09 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13541300000445 (Nordic TX) (all) (temp) (RX) 2026-12-05T00:00:19 10.93°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13554000001d10 (Nordic TX) (all) (humi) (RX) 2026-12-05T00:05:20 74.40%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b135540000190dd (Nordic TX) (all) (pres) (RX) 2026-12-05T00:05:20 1026.21 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1355400000043d (Nordic TX) (all) (temp) (RX) 2026-12-05T00:05:20 10.85°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13566c00001d32 (Nordic TX) (all) (humi) (RX) 2026-12-05T00:10:20 74.74%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13566c000190df (Nordic TX) (all) (pres) (RX) 2026-12-05T00:10:20 1026.23 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13566c00000435 (Nordic TX) (all) (temp) (RX) 2026-12-05T00:10:20 10.77°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13579900001d47 (Nordic TX) (all) (humi) (RX) 2026-12-05T00:15:21 74.95%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b135799000190ee (Nordic TX) (all) (pres) (RX) 2026-12-05T00:15:21 1026.38 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1357990000042d (Nordic TX) (all) (temp) (RX) 2026-12-05T00:15:21 10.69°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1358c600001d59 (Nordic TX) (all) (humi) (RX) 2026-12-05T00:20:22 75.13%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1358c6000190ef (Nordic TX) (all) (pres) (RX) 2026-12-05T00:20:22 1026.39 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1358c600000425 (Nordic TX) (all) (temp) (RX) 2026-12-05T00:20:22 10.61°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1359f200001d73 (Nordic TX) (all) (humi) (RX) 2026-12-05T00:25:22 75.39%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1359f2000190fa (Nordic TX) (all) (pres) (RX) 2026-12-05T00:25:22 1026.50 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1359f200000420 (Nordic TX) (all) (temp) (RX) 2026-12-05T00:25:22 10.56°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b135b1f00001d7c (Nordic TX) (all) (humi) (RX) 2026-12-05T00:30:23 75.48%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b135b1f00019100 (Nordic TX) (all) (pres) (RX) 2026-12-05T00:30:23 1026.56 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b135b1f0000041a (Nordic TX) (all) (temp) (RX) 2026-12-05T00:30:23 10.50°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b135c4c00001d8b (Nordic TX) (all) (humi) (RX) 2026-12-05T00:35:24 75.63%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b135c4c00019101 (Nordic TX) (all) (pres) (RX) 2026-12-05T00:35:24 1026.57 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b135c4c00000415 (Nordic TX) (all) (temp) (RX) 2026-12-05T00:35:24 10.45°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b135d7900001d98 (Nordic TX) (all) (humi) (RX) 2026-12-05T00:40:25 75.76%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b135d79000190ea (Nordic TX) (all) (pres) (RX) 2026-12-05T00:40:25 1026.34 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b135d790000040f (Nordic TX) (all) (temp) (RX) 2026-12-05T00:40:25 10.39°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b135ea500001da6 (Nordic TX) (all) (humi) (RX) 2026-12-05T00:45:25 75.90%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b135ea5000190ee (Nordic TX) (all) (pres) (RX) 2026-12-05T00:45:25 1026.38 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b135ea50000040a (Nordic TX) (all) (temp) (RX) 2026-12-05T00:45:25 10.34°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b135fd200001dac (Nordic TX) (all) (humi) (RX) 2026-12-05T00:50:26 75.96%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b135fd2000190ef (Nordic TX) (all) (pres) (RX) 2026-12-05T00:50:26 1026.39 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b135fd200000404 (Nordic TX) (all) (temp) (RX) 2026-12-05T00:50:26 10.28°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1360ff00001dbf (Nordic TX) (all) (humi) (RX) 2026-12-05T00:55:27 76.15%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1360ff000190f6 (Nordic TX) (all) (pres) (RX) 2026-12-05T00:55:27 1026.46 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1360ff000003ff (Nordic TX) (all) (temp) (RX) 2026-12-05T00:55:27 10.23°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13622b00001dbc (Nordic TX) (all) (humi) (RX) 2026-12-05T01:00:27 76.12%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13622b00019105 (Nordic TX) (all) (pres) (RX) 2026-12-05T01:00:27 1026.61 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13622b000003fb (Nordic TX) (all) (temp) (RX) 2026-12-05T01:00:27 10.19°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13635800001dcd (Nordic TX) (all) (humi) (RX) 2026-12-05T01:05:28 76.29%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b136358000190fe (Nordic TX) (all) (pres) (RX) 2026-12-05T01:05:28 1026.54 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b136358000003f8 (Nordic TX) (all) (temp) (RX) 2026-12-05T01:05:28 10.16°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13648500001de0 (Nordic TX) (all) (humi) (RX) 2026-12-05T01:10:29 76.48%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13648500019106 (Nordic TX) (all) (pres) (RX) 2026-12-05T01:10:29 1026.62 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b136485000003f2 (Nordic TX) (all) (temp) (RX) 2026-12-05T01:10:29 10.10°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1365b100001de2 (Nordic TX) (all) (humi) (RX) 2026-12-05T01:15:29 76.50%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1365b100019112 (Nordic TX) (all) (pres) (RX) 2026-12-05T01:15:29 1026.74 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1365b1000003f0 (Nordic TX) (all) (temp) (RX) 2026-12-05T01:15:29 10.08°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1366de00001ded (Nordic TX) (all) (humi) (RX) 2026-12-05T01:20:30 76.61%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1366de00019117 (Nordic TX) (all) (pres) (RX) 2026-12-05T01:20:30 1026.79 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1366de000003ef (Nordic TX) (all) (temp) (RX) 2026-12-05T01:20:30 10.07°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13680b00001dff (Nordic TX) (all) (humi) (RX) 2026-12-05T01:25:31 76.79%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13680b00019114 (Nordic TX) (all) (pres) (RX) 2026-12-05T01:25:31 1026.76 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13680b000003ed (Nordic TX) (all) (temp) (RX) 2026-12-05T01:25:31 10.05°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13693700001df7 (Nordic TX) (all) (humi) (RX) 2026-12-05T01:30:31 76.71%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13693700019104 (Nordic TX) (all) (pres) (RX) 2026-12-05T01:30:31 1026.60 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b136937000003e8 (Nordic TX) (all) (temp) (RX) 2026-12-05T01:30:31 10.00°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b136a6400001dff (Nordic TX) (all) (humi) (RX) 2026-12-05T01:35:32 76.79%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b136a64000190f7 (Nordic TX) (all) (pres) (RX) 2026-12-05T01:35:32 1026.47 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b136a64000003e4 (Nordic TX) (all) (temp) (RX) 2026-12-05T01:35:32 9.96°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b136b9100001e0c (Nordic TX) (all) (humi) (RX) 2026-12-05T01:40:33 76.92%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b136b91000190fb (Nordic TX) (all) (pres) (RX) 2026-12-05T01:40:33 1026.51 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b136b91000003e0 (Nordic TX) (all) (temp) (RX) 2026-12-05T01:40:33 9.92°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b136cbe00001e06 (Nordic TX) (all) (humi) (RX) 2026-12-05T01:45:34 76.86%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b136cbe000190fd (Nordic TX) (all) (pres) (RX) 2026-12-05T01:45:34 1026.53 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b136cbe000003df (Nordic TX) (all) (temp) (RX) 2026-12-05T01:45:34 9.91°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b136dea00001e10 (Nordic TX) (all) (humi) (RX) 2026-12-05T01:50:34 76.96%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b136dea000190ff (Nordic TX) (all) (pres) (RX) 2026-12-05T01:50:34 1026.55 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b136dea000003dc (Nordic TX) (all) (temp) (RX) 2026-12-05T01:50:34 9.88°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b136f1700001e1d (Nordic TX) (all) (humi) (RX) 2026-12-05T01:55:35 77.09%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b136f170001910e (Nordic TX) (all) (pres) (RX) 2026-12-05T01:55:35 1026.70 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b136f17000003d6 (Nordic TX) (all) (temp) (RX) 2026-12-05T01:55:35 9.82°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13704400001e1b (Nordic TX) (all) (humi) (RX) 2026-12-05T02:00:36 77.07%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13704400019105 (Nordic TX) (all) (pres) (RX) 2026-12-05T02:00:36 1026.61 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b137044000003d2 (Nordic TX) (all) (temp) (RX) 2026-12-05T02:00:36 9.78°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13717000001e30 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:05:36 77.28%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1371700001910b (Nordic TX) (all) (pres) (RX) 2026-12-05T02:05:36 1026.67 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b137170000003cd (Nordic TX) (all) (temp) (RX) 2026-12-05T02:05:36 9.73°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13729d00001e37 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:10:37 77.35%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13729d0001911b (Nordic TX) (all) (pres) (RX) 2026-12-05T02:10:37 1026.83 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13729d000003ca (Nordic TX) (all) (temp) (RX) 2026-12-05T02:10:37 9.70°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1373ca00001e46 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:15:38 77.50%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1373ca00019126 (Nordic TX) (all) (pres) (RX) 2026-12-05T02:15:38 1026.94 hPa
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1373ca000003c6 (Nordic TX) (all) (temp) (RX) 2026-12-05T02:15:38 9.66°C
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1374f600001e44 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:20:38 77.48%
[2026-12-07T15:26:26] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1374f600019123 (Nordic TX) (all) (pres) (RX) 2026-12-05T02:20:38 1026.91 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1374f6000003d8 (Nordic TX) (all) (temp) (RX) 2026-12-05T02:20:38 9.84°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13762300001e28 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:25:39 77.20%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13762300019129 (Nordic TX) (all) (pres) (RX) 2026-12-05T02:25:39 1026.97 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b137623000003db (Nordic TX) (all) (temp) (RX) 2026-12-05T02:25:39 9.87°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13775000001e29 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:30:40 77.21%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1377500001912c (Nordic TX) (all) (pres) (RX) 2026-12-05T02:30:40 1027.00 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b137750000003d5 (Nordic TX) (all) (temp) (RX) 2026-12-05T02:30:40 9.81°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13787c00001e33 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:35:40 77.31%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13787c00019127 (Nordic TX) (all) (pres) (RX) 2026-12-05T02:35:40 1026.95 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13787c000003d2 (Nordic TX) (all) (temp) (RX) 2026-12-05T02:35:40 9.78°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1379a900001e44 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:40:41 77.48%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1379a900019121 (Nordic TX) (all) (pres) (RX) 2026-12-05T02:40:41 1026.89 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1379a9000003cf (Nordic TX) (all) (temp) (RX) 2026-12-05T02:40:41 9.75°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b137ad600001e3e (Nordic TX) (all) (humi) (RX) 2026-12-05T02:45:42 77.42%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b137ad600019125 (Nordic TX) (all) (pres) (RX) 2026-12-05T02:45:42 1026.93 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b137ad6000003cc (Nordic TX) (all) (temp) (RX) 2026-12-05T02:45:42 9.72°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b137c0300001e38 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:50:43 77.36%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b137c030001912b (Nordic TX) (all) (pres) (RX) 2026-12-05T02:50:43 1026.99 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b137c03000003ca (Nordic TX) (all) (temp) (RX) 2026-12-05T02:50:43 9.70°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b137d2f00001e49 (Nordic TX) (all) (humi) (RX) 2026-12-05T02:55:43 77.53%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b137d2f00019131 (Nordic TX) (all) (pres) (RX) 2026-12-05T02:55:43 1027.05 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b137d2f000003c9 (Nordic TX) (all) (temp) (RX) 2026-12-05T02:55:43 9.69°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b137e5c00001e56 (Nordic TX) (all) (humi) (RX) 2026-12-05T03:00:44 77.66%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b137e5c00019131 (Nordic TX) (all) (pres) (RX) 2026-12-05T03:00:44 1027.05 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b137e5c000003c7 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:00:44 9.67°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b137f8900001e56 (Nordic TX) (all) (humi) (RX) 2026-12-05T03:05:45 77.66%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b137f8900019131 (Nordic TX) (all) (pres) (RX) 2026-12-05T03:05:45 1027.05 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b137f89000003c5 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:05:45 9.65°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1380b500001e5f (Nordic TX) (all) (humi) (RX) 2026-12-05T03:10:45 77.75%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1380b500019137 (Nordic TX) (all) (pres) (RX) 2026-12-05T03:10:45 1027.11 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1380b5000003c6 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:10:45 9.66°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1381e200001e72 (Nordic TX) (all) (humi) (RX) 2026-12-05T03:15:46 77.94%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1381e200019133 (Nordic TX) (all) (pres) (RX) 2026-12-05T03:15:46 1027.07 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1381e2000003c5 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:15:46 9.65°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13830f00001e69 (Nordic TX) (all) (humi) (RX) 2026-12-05T03:20:47 77.85%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13830f00019135 (Nordic TX) (all) (pres) (RX) 2026-12-05T03:20:47 1027.09 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13830f000003c5 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:20:47 9.65°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13843b00001e7b (Nordic TX) (all) (humi) (RX) 2026-12-05T03:25:47 78.03%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13843b0001913d (Nordic TX) (all) (pres) (RX) 2026-12-05T03:25:47 1027.17 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13843b000003c7 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:25:47 9.67°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13856800001e7e (Nordic TX) (all) (humi) (RX) 2026-12-05T03:30:48 78.06%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13856800019141 (Nordic TX) (all) (pres) (RX) 2026-12-05T03:30:48 1027.21 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b138568000003c7 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:30:48 9.67°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13869500001e7b (Nordic TX) (all) (humi) (RX) 2026-12-05T03:35:49 78.03%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13869500019142 (Nordic TX) (all) (pres) (RX) 2026-12-05T03:35:49 1027.22 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b138695000003c7 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:35:49 9.67°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1387c100001e75 (Nordic TX) (all) (humi) (RX) 2026-12-05T03:40:49 77.97%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1387c10001914b (Nordic TX) (all) (pres) (RX) 2026-12-05T03:40:49 1027.31 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1387c1000003c5 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:40:49 9.65°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1388ee00001e8c (Nordic TX) (all) (humi) (RX) 2026-12-05T03:45:50 78.20%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1388ee00019150 (Nordic TX) (all) (pres) (RX) 2026-12-05T03:45:50 1027.36 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1388ee000003c5 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:45:50 9.65°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b138a1b00001e95 (Nordic TX) (all) (humi) (RX) 2026-12-05T03:50:51 78.29%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b138a1b0001914c (Nordic TX) (all) (pres) (RX) 2026-12-05T03:50:51 1027.32 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b138a1b000003c7 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:50:51 9.67°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b138b4800001e8a (Nordic TX) (all) (humi) (RX) 2026-12-05T03:55:52 78.18%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b138b480001914d (Nordic TX) (all) (pres) (RX) 2026-12-05T03:55:52 1027.33 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b138b48000003c5 (Nordic TX) (all) (temp) (RX) 2026-12-05T03:55:52 9.65°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b138c7400001e8c (Nordic TX) (all) (humi) (RX) 2026-12-05T04:00:52 78.20%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b138c7400019151 (Nordic TX) (all) (pres) (RX) 2026-12-05T04:00:52 1027.37 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b138c74000003c5 (Nordic TX) (all) (temp) (RX) 2026-12-05T04:00:52 9.65°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b138da100001e91 (Nordic TX) (all) (humi) (RX) 2026-12-05T04:05:53 78.25%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b138da100019154 (Nordic TX) (all) (pres) (RX) 2026-12-05T04:05:53 1027.40 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b138da1000003c9 (Nordic TX) (all) (temp) (RX) 2026-12-05T04:05:53 9.69°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b138ece00001e88 (Nordic TX) (all) (humi) (RX) 2026-12-05T04:10:54 78.16%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b138ece0001915a (Nordic TX) (all) (pres) (RX) 2026-12-05T04:10:54 1027.46 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b138ece000003cd (Nordic TX) (all) (temp) (RX) 2026-12-05T04:10:54 9.73°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b138ffa00001e70 (Nordic TX) (all) (humi) (RX) 2026-12-05T04:15:54 77.92%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b138ffa00019156 (Nordic TX) (all) (pres) (RX) 2026-12-05T04:15:54 1027.42 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b138ffa000003cb (Nordic TX) (all) (temp) (RX) 2026-12-05T04:15:54 9.71°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13912700001e75 (Nordic TX) (all) (humi) (RX) 2026-12-05T04:20:55 77.97%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1391270001915a (Nordic TX) (all) (pres) (RX) 2026-12-05T04:20:55 1027.46 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139127000003cc (Nordic TX) (all) (temp) (RX) 2026-12-05T04:20:55 9.72°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13925400001e72 (Nordic TX) (all) (humi) (RX) 2026-12-05T04:25:56 77.94%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13925400019166 (Nordic TX) (all) (pres) (RX) 2026-12-05T04:25:56 1027.58 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139254000003d0 (Nordic TX) (all) (temp) (RX) 2026-12-05T04:25:56 9.76°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13938000001e70 (Nordic TX) (all) (humi) (RX) 2026-12-05T04:30:56 77.92%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1393800001916d (Nordic TX) (all) (pres) (RX) 2026-12-05T04:30:56 1027.65 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139380000003d3 (Nordic TX) (all) (temp) (RX) 2026-12-05T04:30:56 9.79°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1394ad00001e69 (Nordic TX) (all) (humi) (RX) 2026-12-05T04:35:57 77.85%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1394ad00019172 (Nordic TX) (all) (pres) (RX) 2026-12-05T04:35:57 1027.70 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1394ad000003d8 (Nordic TX) (all) (temp) (RX) 2026-12-05T04:35:57 9.84°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1395da00001e6c (Nordic TX) (all) (humi) (RX) 2026-12-05T04:40:58 77.88%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1395da00019179 (Nordic TX) (all) (pres) (RX) 2026-12-05T04:40:58 1027.77 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1395da000003dc (Nordic TX) (all) (temp) (RX) 2026-12-05T04:40:58 9.88°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13970600001e6c (Nordic TX) (all) (humi) (RX) 2026-12-05T04:45:58 77.88%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1397060001917f (Nordic TX) (all) (pres) (RX) 2026-12-05T04:45:58 1027.83 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139706000003dc (Nordic TX) (all) (temp) (RX) 2026-12-05T04:45:58 9.88°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13983300001e5d (Nordic TX) (all) (humi) (RX) 2026-12-05T04:50:59 77.73%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13983300019185 (Nordic TX) (all) (pres) (RX) 2026-12-05T04:50:59 1027.89 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139833000003df (Nordic TX) (all) (temp) (RX) 2026-12-05T04:50:59 9.91°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13996000001e63 (Nordic TX) (all) (humi) (RX) 2026-12-05T04:56:00 77.79%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1399600001918b (Nordic TX) (all) (pres) (RX) 2026-12-05T04:56:00 1027.95 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139960000003e1 (Nordic TX) (all) (temp) (RX) 2026-12-05T04:56:00 9.93°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b139a8c00001e68 (Nordic TX) (all) (humi) (RX) 2026-12-05T05:01:00 77.84%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b139a8c00019192 (Nordic TX) (all) (pres) (RX) 2026-12-05T05:01:00 1028.02 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139a8c000003e2 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:01:00 9.94°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b139bb900001e5d (Nordic TX) (all) (humi) (RX) 2026-12-05T05:06:01 77.73%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b139bb900019194 (Nordic TX) (all) (pres) (RX) 2026-12-05T05:06:01 1028.04 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139bb9000003e6 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:06:01 9.98°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b139ce600001e4b (Nordic TX) (all) (humi) (RX) 2026-12-05T05:11:02 77.55%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b139ce60001919d (Nordic TX) (all) (pres) (RX) 2026-12-05T05:11:02 1028.13 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139ce6000003ea (Nordic TX) (all) (temp) (RX) 2026-12-05T05:11:02 10.02°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b139e1300001e4f (Nordic TX) (all) (humi) (RX) 2026-12-05T05:16:03 77.59%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b139e1300019198 (Nordic TX) (all) (pres) (RX) 2026-12-05T05:16:03 1028.08 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139e13000003e9 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:16:03 10.01°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b139f3f00001e54 (Nordic TX) (all) (humi) (RX) 2026-12-05T05:21:03 77.64%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b139f3f0001919e (Nordic TX) (all) (pres) (RX) 2026-12-05T05:21:03 1028.14 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b139f3f000003e7 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:21:03 9.99°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13a06c00001e4d (Nordic TX) (all) (humi) (RX) 2026-12-05T05:26:04 77.57%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13a06c000191a0 (Nordic TX) (all) (pres) (RX) 2026-12-05T05:26:04 1028.16 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13a06c000003e6 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:26:04 9.98°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13a19900001e59 (Nordic TX) (all) (humi) (RX) 2026-12-05T05:31:05 77.69%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13a199000191a9 (Nordic TX) (all) (pres) (RX) 2026-12-05T05:31:05 1028.25 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13a199000003e6 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:31:05 9.98°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13a2c500001e59 (Nordic TX) (all) (humi) (RX) 2026-12-05T05:36:05 77.69%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13a2c5000191a7 (Nordic TX) (all) (pres) (RX) 2026-12-05T05:36:05 1028.23 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13a2c5000003e5 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:36:05 9.97°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13a3f200001e5b (Nordic TX) (all) (humi) (RX) 2026-12-05T05:41:06 77.71%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13a3f2000191ac (Nordic TX) (all) (pres) (RX) 2026-12-05T05:41:06 1028.28 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13a3f2000003e2 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:41:06 9.94°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13a51f00001e60 (Nordic TX) (all) (humi) (RX) 2026-12-05T05:46:07 77.76%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13a51f000191b0 (Nordic TX) (all) (pres) (RX) 2026-12-05T05:46:07 1028.32 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13a51f000003e1 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:46:07 9.93°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13a64b00001e66 (Nordic TX) (all) (humi) (RX) 2026-12-05T05:51:07 77.82%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13a64b000191ae (Nordic TX) (all) (pres) (RX) 2026-12-05T05:51:07 1028.30 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13a64b000003e1 (Nordic TX) (all) (temp) (RX) 2026-12-05T05:51:07 9.93°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13a77800001e68 (Nordic TX) (all) (humi) (RX) 2026-12-05T05:56:08 77.84%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13a778000191ad (Nordic TX) (all) (pres) (RX) 2026-12-05T05:56:08 1028.29 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13a778000003dd (Nordic TX) (all) (temp) (RX) 2026-12-05T05:56:08 9.89°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13a8a500001e63 (Nordic TX) (all) (humi) (RX) 2026-12-05T06:01:09 77.79%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13a8a5000191b0 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:01:09 1028.32 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13a8a5000003d9 (Nordic TX) (all) (temp) (RX) 2026-12-05T06:01:09 9.85°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13a9d100001e76 (Nordic TX) (all) (humi) (RX) 2026-12-05T06:06:09 77.98%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13a9d1000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:06:09 1028.36 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13a9d1000003d6 (Nordic TX) (all) (temp) (RX) 2026-12-05T06:06:09 9.82°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13aafe00001e8f (Nordic TX) (all) (humi) (RX) 2026-12-05T06:11:10 78.23%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13aafe000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:11:10 1028.36 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13aafe000003ce (Nordic TX) (all) (temp) (RX) 2026-12-05T06:11:10 9.74°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13ac2b00001e9f (Nordic TX) (all) (humi) (RX) 2026-12-05T06:16:11 78.39%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13ac2b000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:16:11 1028.36 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13ac2b000003c6 (Nordic TX) (all) (temp) (RX) 2026-12-05T06:16:11 9.66°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13ad5800001eb5 (Nordic TX) (all) (humi) (RX) 2026-12-05T06:21:12 78.61%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13ad58000191b2 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:21:12 1028.34 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13ad58000003c5 (Nordic TX) (all) (temp) (RX) 2026-12-05T06:21:12 9.65°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13ae8400001ecd (Nordic TX) (all) (humi) (RX) 2026-12-05T06:26:12 78.85%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13ae84000191ae (Nordic TX) (all) (pres) (RX) 2026-12-05T06:26:12 1028.30 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13ae84000003bf (Nordic TX) (all) (temp) (RX) 2026-12-05T06:26:12 9.59°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13afb100001ed2 (Nordic TX) (all) (humi) (RX) 2026-12-05T06:31:13 78.90%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13afb1000191a7 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:31:13 1028.23 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13afb1000003bc (Nordic TX) (all) (temp) (RX) 2026-12-05T06:31:13 9.56°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13b0de00001ed8 (Nordic TX) (all) (humi) (RX) 2026-12-05T06:36:14 78.96%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13b0de000191aa (Nordic TX) (all) (pres) (RX) 2026-12-05T06:36:14 1028.26 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13b0de000003bb (Nordic TX) (all) (temp) (RX) 2026-12-05T06:36:14 9.55°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13b20a00001eea (Nordic TX) (all) (humi) (RX) 2026-12-05T06:41:14 79.14%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13b20a000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:41:14 1028.36 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13b20a000003ba (Nordic TX) (all) (temp) (RX) 2026-12-05T06:41:14 9.54°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13b33700001eec (Nordic TX) (all) (humi) (RX) 2026-12-05T06:46:15 79.16%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13b337000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:46:15 1028.36 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13b337000003bb (Nordic TX) (all) (temp) (RX) 2026-12-05T06:46:15 9.55°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13b46400001ee2 (Nordic TX) (all) (humi) (RX) 2026-12-05T06:51:16 79.06%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13b464000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:51:16 1028.36 hPa
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13b464000003bb (Nordic TX) (all) (temp) (RX) 2026-12-05T06:51:16 9.55°C
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13b59000001ee9 (Nordic TX) (all) (humi) (RX) 2026-12-05T06:56:16 79.13%
[2026-12-07T15:26:27] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13b590000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-05T06:56:16 1028.36 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13b590000003ba (Nordic TX) (all) (temp) (RX) 2026-12-05T06:56:16 9.54°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13b6bd00001eeb (Nordic TX) (all) (humi) (RX) 2026-12-05T07:01:17 79.15%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13b6bd000191b0 (Nordic TX) (all) (pres) (RX) 2026-12-05T07:01:17 1028.32 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13b6bd000003b9 (Nordic TX) (all) (temp) (RX) 2026-12-05T07:01:17 9.53°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13b7ea00001ee2 (Nordic TX) (all) (humi) (RX) 2026-12-05T07:06:18 79.06%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13b7ea000191ac (Nordic TX) (all) (pres) (RX) 2026-12-05T07:06:18 1028.28 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13b7ea000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-05T07:06:18 9.52°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13b91600001ee0 (Nordic TX) (all) (humi) (RX) 2026-12-05T07:11:18 79.04%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13b916000191a6 (Nordic TX) (all) (pres) (RX) 2026-12-05T07:11:18 1028.22 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13b916000003b6 (Nordic TX) (all) (temp) (RX) 2026-12-05T07:11:18 9.50°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13ba4300001ee2 (Nordic TX) (all) (humi) (RX) 2026-12-05T07:16:19 79.06%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13ba43000191a3 (Nordic TX) (all) (pres) (RX) 2026-12-05T07:16:19 1028.19 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13ba43000003b7 (Nordic TX) (all) (temp) (RX) 2026-12-05T07:16:19 9.51°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13bb7000001edf (Nordic TX) (all) (humi) (RX) 2026-12-05T07:21:20 79.03%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13bb70000191a1 (Nordic TX) (all) (pres) (RX) 2026-12-05T07:21:20 1028.17 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13bb70000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-05T07:21:20 9.52°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13bc9d00001eda (Nordic TX) (all) (humi) (RX) 2026-12-05T07:26:21 78.98%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13bc9d000191a4 (Nordic TX) (all) (pres) (RX) 2026-12-05T07:26:21 1028.20 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13bc9d000003bc (Nordic TX) (all) (temp) (RX) 2026-12-05T07:26:21 9.56°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13bdc900001eda (Nordic TX) (all) (humi) (RX) 2026-12-05T07:31:21 78.98%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13bdc90001919d (Nordic TX) (all) (pres) (RX) 2026-12-05T07:31:21 1028.13 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13bdc9000003bd (Nordic TX) (all) (temp) (RX) 2026-12-05T07:31:21 9.57°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13bef600001ed2 (Nordic TX) (all) (humi) (RX) 2026-12-05T07:36:22 78.90%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13bef60001919c (Nordic TX) (all) (pres) (RX) 2026-12-05T07:36:22 1028.12 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13bef6000003bf (Nordic TX) (all) (temp) (RX) 2026-12-05T07:36:22 9.59°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13c02300001ecc (Nordic TX) (all) (humi) (RX) 2026-12-05T07:41:23 78.84%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13c0230001919e (Nordic TX) (all) (pres) (RX) 2026-12-05T07:41:23 1028.14 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13c023000003c2 (Nordic TX) (all) (temp) (RX) 2026-12-05T07:41:23 9.62°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13c14f00001ecc (Nordic TX) (all) (humi) (RX) 2026-12-05T07:46:23 78.84%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13c14f0001919f (Nordic TX) (all) (pres) (RX) 2026-12-05T07:46:23 1028.15 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13c14f000003c6 (Nordic TX) (all) (temp) (RX) 2026-12-05T07:46:23 9.66°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13c27c00001ec4 (Nordic TX) (all) (humi) (RX) 2026-12-05T07:51:24 78.76%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13c27c0001919e (Nordic TX) (all) (pres) (RX) 2026-12-05T07:51:24 1028.14 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13c27c000003ca (Nordic TX) (all) (temp) (RX) 2026-12-05T07:51:24 9.70°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13c3a900001eba (Nordic TX) (all) (humi) (RX) 2026-12-05T07:56:25 78.66%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13c3a90001919f (Nordic TX) (all) (pres) (RX) 2026-12-05T07:56:25 1028.15 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13c3a9000003cd (Nordic TX) (all) (temp) (RX) 2026-12-05T07:56:25 9.73°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13c4d500001ebe (Nordic TX) (all) (humi) (RX) 2026-12-05T08:01:25 78.70%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13c4d500019197 (Nordic TX) (all) (pres) (RX) 2026-12-05T08:01:25 1028.07 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13c4d5000003cf (Nordic TX) (all) (temp) (RX) 2026-12-05T08:01:25 9.75°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13c60200001eb7 (Nordic TX) (all) (humi) (RX) 2026-12-05T08:06:26 78.63%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13c6020001918e (Nordic TX) (all) (pres) (RX) 2026-12-05T08:06:26 1027.98 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13c602000003ce (Nordic TX) (all) (temp) (RX) 2026-12-05T08:06:26 9.74°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13c72f00001eb5 (Nordic TX) (all) (humi) (RX) 2026-12-05T08:11:27 78.61%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13c72f0001918f (Nordic TX) (all) (pres) (RX) 2026-12-05T08:11:27 1027.99 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13c72f000003ce (Nordic TX) (all) (temp) (RX) 2026-12-05T08:11:27 9.74°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13c85b00001eb5 (Nordic TX) (all) (humi) (RX) 2026-12-05T08:16:27 78.61%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13c85b0001919a (Nordic TX) (all) (pres) (RX) 2026-12-05T08:16:27 1028.10 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13c85b000003d1 (Nordic TX) (all) (temp) (RX) 2026-12-05T08:16:27 9.77°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13c98800001eae (Nordic TX) (all) (humi) (RX) 2026-12-05T08:21:28 78.54%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13c9880001919b (Nordic TX) (all) (pres) (RX) 2026-12-05T08:21:28 1028.11 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13c988000003d1 (Nordic TX) (all) (temp) (RX) 2026-12-05T08:21:28 9.77°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13cab500001eb7 (Nordic TX) (all) (humi) (RX) 2026-12-05T08:26:29 78.63%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13cab5000191a2 (Nordic TX) (all) (pres) (RX) 2026-12-05T08:26:29 1028.18 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13cab5000003d1 (Nordic TX) (all) (temp) (RX) 2026-12-05T08:26:29 9.77°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13cbe200001eb4 (Nordic TX) (all) (humi) (RX) 2026-12-05T08:31:30 78.60%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13cbe2000191a1 (Nordic TX) (all) (pres) (RX) 2026-12-05T08:31:30 1028.17 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13cbe2000003d2 (Nordic TX) (all) (temp) (RX) 2026-12-05T08:31:30 9.78°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13cd0e00001ead (Nordic TX) (all) (humi) (RX) 2026-12-05T08:36:30 78.53%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13cd0e0001919f (Nordic TX) (all) (pres) (RX) 2026-12-05T08:36:30 1028.15 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13cd0e000003d1 (Nordic TX) (all) (temp) (RX) 2026-12-05T08:36:30 9.77°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13ce3b00001ea9 (Nordic TX) (all) (humi) (RX) 2026-12-05T08:41:31 78.49%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13ce3b000191a0 (Nordic TX) (all) (pres) (RX) 2026-12-05T08:41:31 1028.16 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13ce3b000003d0 (Nordic TX) (all) (temp) (RX) 2026-12-05T08:41:31 9.76°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13cf6800001ea2 (Nordic TX) (all) (humi) (RX) 2026-12-05T08:46:32 78.42%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13cf680001919b (Nordic TX) (all) (pres) (RX) 2026-12-05T08:46:32 1028.11 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13cf68000003cb (Nordic TX) (all) (temp) (RX) 2026-12-05T08:46:32 9.71°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13d09400001e93 (Nordic TX) (all) (humi) (RX) 2026-12-05T08:51:32 78.27%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13d09400019192 (Nordic TX) (all) (pres) (RX) 2026-12-05T08:51:32 1028.02 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13d094000003c0 (Nordic TX) (all) (temp) (RX) 2026-12-05T08:51:32 9.60°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13d1c100001e9f (Nordic TX) (all) (humi) (RX) 2026-12-05T08:56:33 78.39%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13d1c100019191 (Nordic TX) (all) (pres) (RX) 2026-12-05T08:56:33 1028.01 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13d1c1000003ab (Nordic TX) (all) (temp) (RX) 2026-12-05T08:56:33 9.39°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13d2ee00001ebd (Nordic TX) (all) (humi) (RX) 2026-12-05T09:01:34 78.69%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13d2ee0001918a (Nordic TX) (all) (pres) (RX) 2026-12-05T09:01:34 1027.94 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13d2ee00000393 (Nordic TX) (all) (temp) (RX) 2026-12-05T09:01:34 9.15°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13d41a00001ed5 (Nordic TX) (all) (humi) (RX) 2026-12-05T09:06:34 78.93%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13d41a00019182 (Nordic TX) (all) (pres) (RX) 2026-12-05T09:06:34 1027.86 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13d41a0000037b (Nordic TX) (all) (temp) (RX) 2026-12-05T09:06:34 8.91°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13d54700001ef3 (Nordic TX) (all) (humi) (RX) 2026-12-05T09:11:35 79.23%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13d54700019182 (Nordic TX) (all) (pres) (RX) 2026-12-05T09:11:35 1027.86 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13d54700000366 (Nordic TX) (all) (temp) (RX) 2026-12-05T09:11:35 8.70°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13d67400001f1f (Nordic TX) (all) (humi) (RX) 2026-12-05T09:16:36 79.67%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13d6740001918c (Nordic TX) (all) (pres) (RX) 2026-12-05T09:16:36 1027.96 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13d67400000357 (Nordic TX) (all) (temp) (RX) 2026-12-05T09:16:36 8.55°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13d7a000001f3f (Nordic TX) (all) (humi) (RX) 2026-12-05T09:21:36 79.99%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13d7a00001918e (Nordic TX) (all) (pres) (RX) 2026-12-05T09:21:36 1027.98 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13d7a00000034c (Nordic TX) (all) (temp) (RX) 2026-12-05T09:21:36 8.44°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13d8cd00001f58 (Nordic TX) (all) (humi) (RX) 2026-12-05T09:26:37 80.24%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13d8cd00019190 (Nordic TX) (all) (pres) (RX) 2026-12-05T09:26:37 1028.00 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13d8cd00000349 (Nordic TX) (all) (temp) (RX) 2026-12-05T09:26:37 8.41°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13d9fa00001f68 (Nordic TX) (all) (humi) (RX) 2026-12-05T09:31:38 80.40%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13d9fa0001918c (Nordic TX) (all) (pres) (RX) 2026-12-05T09:31:38 1027.96 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13d9fa00000347 (Nordic TX) (all) (temp) (RX) 2026-12-05T09:31:38 8.39°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13db2600001f73 (Nordic TX) (all) (humi) (RX) 2026-12-05T09:36:38 80.51%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13db2600019193 (Nordic TX) (all) (pres) (RX) 2026-12-05T09:36:38 1028.03 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13db2600000346 (Nordic TX) (all) (temp) (RX) 2026-12-05T09:36:38 8.38°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13dc5300001f7b (Nordic TX) (all) (humi) (RX) 2026-12-05T09:41:39 80.59%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13dc5300019196 (Nordic TX) (all) (pres) (RX) 2026-12-05T09:41:39 1028.06 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13dc5300000349 (Nordic TX) (all) (temp) (RX) 2026-12-05T09:41:39 8.41°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13dd8000001f8d (Nordic TX) (all) (humi) (RX) 2026-12-05T09:46:40 80.77%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13dd8000019193 (Nordic TX) (all) (pres) (RX) 2026-12-05T09:46:40 1028.03 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13dd800000034e (Nordic TX) (all) (temp) (RX) 2026-12-05T09:46:40 8.46°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13dead00001f85 (Nordic TX) (all) (humi) (RX) 2026-12-05T09:51:41 80.69%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13dead0001919a (Nordic TX) (all) (pres) (RX) 2026-12-05T09:51:41 1028.10 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13dead00000352 (Nordic TX) (all) (temp) (RX) 2026-12-05T09:51:41 8.50°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13dfd900001f8b (Nordic TX) (all) (humi) (RX) 2026-12-05T09:56:41 80.75%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13dfd9000191a6 (Nordic TX) (all) (pres) (RX) 2026-12-05T09:56:41 1028.22 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13dfd900000358 (Nordic TX) (all) (temp) (RX) 2026-12-05T09:56:41 8.56°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13e10600001f90 (Nordic TX) (all) (humi) (RX) 2026-12-05T10:01:42 80.80%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13e106000191af (Nordic TX) (all) (pres) (RX) 2026-12-05T10:01:42 1028.31 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13e10600000361 (Nordic TX) (all) (temp) (RX) 2026-12-05T10:01:42 8.65°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13e23300001f82 (Nordic TX) (all) (humi) (RX) 2026-12-05T10:06:43 80.66%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13e233000191ac (Nordic TX) (all) (pres) (RX) 2026-12-05T10:06:43 1028.28 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13e2330000036a (Nordic TX) (all) (temp) (RX) 2026-12-05T10:06:43 8.74°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13e35f00001f77 (Nordic TX) (all) (humi) (RX) 2026-12-05T10:11:43 80.55%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13e35f000191b5 (Nordic TX) (all) (pres) (RX) 2026-12-05T10:11:43 1028.37 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13e35f00000370 (Nordic TX) (all) (temp) (RX) 2026-12-05T10:11:43 8.80°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13e48c00001f80 (Nordic TX) (all) (humi) (RX) 2026-12-05T10:16:44 80.64%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13e48c000191b7 (Nordic TX) (all) (pres) (RX) 2026-12-05T10:16:44 1028.39 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13e48c00000377 (Nordic TX) (all) (temp) (RX) 2026-12-05T10:16:44 8.87°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13e5b900001f6e (Nordic TX) (all) (humi) (RX) 2026-12-05T10:21:45 80.46%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13e5b9000191b8 (Nordic TX) (all) (pres) (RX) 2026-12-05T10:21:45 1028.40 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13e5b900000380 (Nordic TX) (all) (temp) (RX) 2026-12-05T10:21:45 8.96°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13e6e500001f66 (Nordic TX) (all) (humi) (RX) 2026-12-05T10:26:45 80.38%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13e6e5000191b8 (Nordic TX) (all) (pres) (RX) 2026-12-05T10:26:45 1028.40 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13e6e500000385 (Nordic TX) (all) (temp) (RX) 2026-12-05T10:26:45 9.01°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13e81200001f62 (Nordic TX) (all) (humi) (RX) 2026-12-05T10:31:46 80.34%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13e812000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-05T10:31:46 1028.36 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13e81200000388 (Nordic TX) (all) (temp) (RX) 2026-12-05T10:31:46 9.04°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13e93f00001f56 (Nordic TX) (all) (humi) (RX) 2026-12-05T10:36:47 80.22%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13e93f000191ad (Nordic TX) (all) (pres) (RX) 2026-12-05T10:36:47 1028.29 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13e93f0000038f (Nordic TX) (all) (temp) (RX) 2026-12-05T10:36:47 9.11°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13ea6b00001f3c (Nordic TX) (all) (humi) (RX) 2026-12-05T10:41:47 79.96%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13ea6b000191aa (Nordic TX) (all) (pres) (RX) 2026-12-05T10:41:47 1028.26 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13ea6b00000392 (Nordic TX) (all) (temp) (RX) 2026-12-05T10:41:47 9.14°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13eb9800001f26 (Nordic TX) (all) (humi) (RX) 2026-12-05T10:46:48 79.74%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13eb98000191a6 (Nordic TX) (all) (pres) (RX) 2026-12-05T10:46:48 1028.22 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13eb9800000389 (Nordic TX) (all) (temp) (RX) 2026-12-05T10:46:48 9.05°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13ecc500001f31 (Nordic TX) (all) (humi) (RX) 2026-12-05T10:51:49 79.85%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13ecc50001919e (Nordic TX) (all) (pres) (RX) 2026-12-05T10:51:49 1028.14 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13ecc500000374 (Nordic TX) (all) (temp) (RX) 2026-12-05T10:51:49 8.84°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13edf200001f2b (Nordic TX) (all) (humi) (RX) 2026-12-05T10:56:50 79.79%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13edf20001919a (Nordic TX) (all) (pres) (RX) 2026-12-05T10:56:50 1028.10 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13edf20000035e (Nordic TX) (all) (temp) (RX) 2026-12-05T10:56:50 8.62°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13ef1e00001f4c (Nordic TX) (all) (humi) (RX) 2026-12-05T11:01:50 80.12%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13ef1e000191a1 (Nordic TX) (all) (pres) (RX) 2026-12-05T11:01:50 1028.17 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13ef1e00000347 (Nordic TX) (all) (temp) (RX) 2026-12-05T11:01:50 8.39°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13f04b00001f68 (Nordic TX) (all) (humi) (RX) 2026-12-05T11:06:51 80.40%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13f04b0001919e (Nordic TX) (all) (pres) (RX) 2026-12-05T11:06:51 1028.14 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13f04b00000334 (Nordic TX) (all) (temp) (RX) 2026-12-05T11:06:51 8.20°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13f17800001f66 (Nordic TX) (all) (humi) (RX) 2026-12-05T11:11:52 80.38%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13f1780001919d (Nordic TX) (all) (pres) (RX) 2026-12-05T11:11:52 1028.13 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13f17800000323 (Nordic TX) (all) (temp) (RX) 2026-12-05T11:11:52 8.03°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13f2a400001f80 (Nordic TX) (all) (humi) (RX) 2026-12-05T11:16:52 80.64%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13f2a4000191a1 (Nordic TX) (all) (pres) (RX) 2026-12-05T11:16:52 1028.17 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13f2a400000315 (Nordic TX) (all) (temp) (RX) 2026-12-05T11:16:52 7.89°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13f3d100001f9b (Nordic TX) (all) (humi) (RX) 2026-12-05T11:21:53 80.91%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13f3d1000191a0 (Nordic TX) (all) (pres) (RX) 2026-12-05T11:21:53 1028.16 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13f3d100000309 (Nordic TX) (all) (temp) (RX) 2026-12-05T11:21:53 7.77°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13f4fe00001fc0 (Nordic TX) (all) (humi) (RX) 2026-12-05T11:26:54 81.28%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13f4fe000191a3 (Nordic TX) (all) (pres) (RX) 2026-12-05T11:26:54 1028.19 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13f4fe000002ff (Nordic TX) (all) (temp) (RX) 2026-12-05T11:26:54 7.67°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13f62a00001fcc (Nordic TX) (all) (humi) (RX) 2026-12-05T11:31:54 81.40%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13f62a000191a4 (Nordic TX) (all) (pres) (RX) 2026-12-05T11:31:54 1028.20 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13f62a000002f7 (Nordic TX) (all) (temp) (RX) 2026-12-05T11:31:54 7.59°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13f75700001fd9 (Nordic TX) (all) (humi) (RX) 2026-12-05T11:36:55 81.53%
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13f7570001919b (Nordic TX) (all) (pres) (RX) 2026-12-05T11:36:55 1028.11 hPa
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13f757000002ec (Nordic TX) (all) (temp) (RX) 2026-12-05T11:36:55 7.48°C
[2026-12-07T15:26:28] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13f88400001ffc (Nordic TX) (all) (humi) (RX) 2026-12-05T11:41:56 81.88%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13f884000191a1 (Nordic TX) (all) (pres) (RX) 2026-12-05T11:41:56 1028.17 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13f884000002e1 (Nordic TX) (all) (temp) (RX) 2026-12-05T11:41:56 7.37°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13f9b000001fec (Nordic TX) (all) (humi) (RX) 2026-12-05T11:46:56 81.72%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13f9b0000191a6 (Nordic TX) (all) (pres) (RX) 2026-12-05T11:46:56 1028.22 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13f9b0000002d7 (Nordic TX) (all) (temp) (RX) 2026-12-05T11:46:56 7.27°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13fadd00001ff7 (Nordic TX) (all) (humi) (RX) 2026-12-05T11:51:57 81.83%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13fadd000191b3 (Nordic TX) (all) (pres) (RX) 2026-12-05T11:51:57 1028.35 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13fadd000002cf (Nordic TX) (all) (temp) (RX) 2026-12-05T11:51:57 7.19°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13fc0a0000201a (Nordic TX) (all) (humi) (RX) 2026-12-05T11:56:58 82.18%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13fc0a000191ac (Nordic TX) (all) (pres) (RX) 2026-12-05T11:56:58 1028.28 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13fc0a000002ca (Nordic TX) (all) (temp) (RX) 2026-12-05T11:56:58 7.14°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13fd3700002027 (Nordic TX) (all) (humi) (RX) 2026-12-05T12:01:59 82.31%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13fd37000191a3 (Nordic TX) (all) (pres) (RX) 2026-12-05T12:01:59 1028.19 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13fd37000002cb (Nordic TX) (all) (temp) (RX) 2026-12-05T12:01:59 7.15°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13fe6300002040 (Nordic TX) (all) (humi) (RX) 2026-12-05T12:06:59 82.56%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13fe630001919d (Nordic TX) (all) (pres) (RX) 2026-12-05T12:06:59 1028.13 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13fe63000002ce (Nordic TX) (all) (temp) (RX) 2026-12-05T12:06:59 7.18°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b13ff9000002061 (Nordic TX) (all) (humi) (RX) 2026-12-05T12:12:00 82.89%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b13ff9000019194 (Nordic TX) (all) (pres) (RX) 2026-12-05T12:12:00 1028.04 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b13ff90000002d1 (Nordic TX) (all) (temp) (RX) 2026-12-05T12:12:00 7.21°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1400bd00002092 (Nordic TX) (all) (humi) (RX) 2026-12-05T12:17:01 83.38%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1400bd00019195 (Nordic TX) (all) (pres) (RX) 2026-12-05T12:17:01 1028.05 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1400bd000002e2 (Nordic TX) (all) (temp) (RX) 2026-12-05T12:17:01 7.38°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1401e900002099 (Nordic TX) (all) (humi) (RX) 2026-12-05T12:22:01 83.45%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1401e900019192 (Nordic TX) (all) (pres) (RX) 2026-12-05T12:22:01 1028.02 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1401e9000002fa (Nordic TX) (all) (temp) (RX) 2026-12-05T12:22:01 7.62°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1403160000207a (Nordic TX) (all) (humi) (RX) 2026-12-05T12:27:02 83.14%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1403160001918f (Nordic TX) (all) (pres) (RX) 2026-12-05T12:27:02 1027.99 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14031600000310 (Nordic TX) (all) (temp) (RX) 2026-12-05T12:27:02 7.84°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14044300002063 (Nordic TX) (all) (humi) (RX) 2026-12-05T12:32:03 82.91%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1404430001918e (Nordic TX) (all) (pres) (RX) 2026-12-05T12:32:03 1027.98 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1404430000031e (Nordic TX) (all) (temp) (RX) 2026-12-05T12:32:03 7.98°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14056f0000202d (Nordic TX) (all) (humi) (RX) 2026-12-05T12:37:03 82.37%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14056f00019189 (Nordic TX) (all) (pres) (RX) 2026-12-05T12:37:03 1027.93 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14056f00000323 (Nordic TX) (all) (temp) (RX) 2026-12-05T12:37:03 8.03°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14069c00002015 (Nordic TX) (all) (humi) (RX) 2026-12-05T12:42:04 82.13%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14069c00019181 (Nordic TX) (all) (pres) (RX) 2026-12-05T12:42:04 1027.85 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14069c00000317 (Nordic TX) (all) (temp) (RX) 2026-12-05T12:42:04 7.91°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1407c900001ffa (Nordic TX) (all) (humi) (RX) 2026-12-05T12:47:05 81.86%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1407c900019180 (Nordic TX) (all) (pres) (RX) 2026-12-05T12:47:05 1027.84 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1407c900000307 (Nordic TX) (all) (temp) (RX) 2026-12-05T12:47:05 7.75°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1408f500001fdb (Nordic TX) (all) (humi) (RX) 2026-12-05T12:52:05 81.55%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1408f50001918a (Nordic TX) (all) (pres) (RX) 2026-12-05T12:52:05 1027.94 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1408f5000002f3 (Nordic TX) (all) (temp) (RX) 2026-12-05T12:52:05 7.55°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b140a2200002013 (Nordic TX) (all) (humi) (RX) 2026-12-05T12:57:06 82.11%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b140a2200019194 (Nordic TX) (all) (pres) (RX) 2026-12-05T12:57:06 1028.04 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b140a22000002e3 (Nordic TX) (all) (temp) (RX) 2026-12-05T12:57:06 7.39°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b140b4f0000204c (Nordic TX) (all) (humi) (RX) 2026-12-05T13:02:07 82.68%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b140b4f0001919d (Nordic TX) (all) (pres) (RX) 2026-12-05T13:02:07 1028.13 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b140b4f000002e1 (Nordic TX) (all) (temp) (RX) 2026-12-05T13:02:07 7.37°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b140c7c00002072 (Nordic TX) (all) (humi) (RX) 2026-12-05T13:07:08 83.06%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b140c7c000191a0 (Nordic TX) (all) (pres) (RX) 2026-12-05T13:07:08 1028.16 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b140c7c000002e9 (Nordic TX) (all) (temp) (RX) 2026-12-05T13:07:08 7.45°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b140da80000207b (Nordic TX) (all) (humi) (RX) 2026-12-05T13:12:08 83.15%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b140da8000191a3 (Nordic TX) (all) (pres) (RX) 2026-12-05T13:12:08 1028.19 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b140da8000002f6 (Nordic TX) (all) (temp) (RX) 2026-12-05T13:12:08 7.58°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b140ed50000207e (Nordic TX) (all) (humi) (RX) 2026-12-05T13:17:09 83.18%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b140ed5000191aa (Nordic TX) (all) (pres) (RX) 2026-12-05T13:17:09 1028.26 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b140ed5000002ff (Nordic TX) (all) (temp) (RX) 2026-12-05T13:17:09 7.67°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14100200002071 (Nordic TX) (all) (humi) (RX) 2026-12-05T13:22:10 83.05%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1410020001919c (Nordic TX) (all) (pres) (RX) 2026-12-05T13:22:10 1028.12 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14100200000307 (Nordic TX) (all) (temp) (RX) 2026-12-05T13:22:10 7.75°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14112e00002064 (Nordic TX) (all) (humi) (RX) 2026-12-05T13:27:10 82.92%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14112e000191a1 (Nordic TX) (all) (pres) (RX) 2026-12-05T13:27:10 1028.17 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14112e00000310 (Nordic TX) (all) (temp) (RX) 2026-12-05T13:27:10 7.84°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14125b0000206d (Nordic TX) (all) (humi) (RX) 2026-12-05T13:32:11 83.01%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14125b000191a1 (Nordic TX) (all) (pres) (RX) 2026-12-05T13:32:11 1028.17 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14125b00000312 (Nordic TX) (all) (temp) (RX) 2026-12-05T13:32:11 7.86°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14138800002074 (Nordic TX) (all) (humi) (RX) 2026-12-05T13:37:12 83.08%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1413880001919e (Nordic TX) (all) (pres) (RX) 2026-12-05T13:37:12 1028.14 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14138800000316 (Nordic TX) (all) (temp) (RX) 2026-12-05T13:37:12 7.90°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1414b400002070 (Nordic TX) (all) (humi) (RX) 2026-12-05T13:42:12 83.04%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1414b400019193 (Nordic TX) (all) (pres) (RX) 2026-12-05T13:42:12 1028.03 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1414b40000031b (Nordic TX) (all) (temp) (RX) 2026-12-05T13:42:12 7.95°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1415e10000206d (Nordic TX) (all) (humi) (RX) 2026-12-05T13:47:13 83.01%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1415e100019189 (Nordic TX) (all) (pres) (RX) 2026-12-05T13:47:13 1027.93 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1415e100000323 (Nordic TX) (all) (temp) (RX) 2026-12-05T13:47:13 8.03°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14170e0000205b (Nordic TX) (all) (humi) (RX) 2026-12-05T13:52:14 82.83%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14170e00019195 (Nordic TX) (all) (pres) (RX) 2026-12-05T13:52:14 1028.05 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14170e00000328 (Nordic TX) (all) (temp) (RX) 2026-12-05T13:52:14 8.08°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14183a00002055 (Nordic TX) (all) (humi) (RX) 2026-12-05T13:57:14 82.77%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14183a0001919f (Nordic TX) (all) (pres) (RX) 2026-12-05T13:57:14 1028.15 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14183a0000032d (Nordic TX) (all) (temp) (RX) 2026-12-05T13:57:14 8.13°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14196700002063 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:02:15 82.91%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b141967000191ab (Nordic TX) (all) (pres) (RX) 2026-12-05T14:02:15 1028.27 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14196700000332 (Nordic TX) (all) (temp) (RX) 2026-12-05T14:02:15 8.18°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b141a9400002068 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:07:16 82.96%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b141a94000191ae (Nordic TX) (all) (pres) (RX) 2026-12-05T14:07:16 1028.30 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b141a940000033e (Nordic TX) (all) (temp) (RX) 2026-12-05T14:07:16 8.30°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b141bc000002058 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:12:16 82.80%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b141bc0000191ab (Nordic TX) (all) (pres) (RX) 2026-12-05T14:12:16 1028.27 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b141bc000000349 (Nordic TX) (all) (temp) (RX) 2026-12-05T14:12:16 8.41°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b141ced00002046 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:17:17 82.62%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b141ced000191b1 (Nordic TX) (all) (pres) (RX) 2026-12-05T14:17:17 1028.33 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b141ced00000352 (Nordic TX) (all) (temp) (RX) 2026-12-05T14:17:17 8.50°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b141e1a00002036 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:22:18 82.46%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b141e1a000191a6 (Nordic TX) (all) (pres) (RX) 2026-12-05T14:22:18 1028.22 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b141e1a00000357 (Nordic TX) (all) (temp) (RX) 2026-12-05T14:22:18 8.55°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b141f4700002011 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:27:19 82.09%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b141f47000191a4 (Nordic TX) (all) (pres) (RX) 2026-12-05T14:27:19 1028.20 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b141f4700000355 (Nordic TX) (all) (temp) (RX) 2026-12-05T14:27:19 8.53°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14207300002002 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:32:19 81.94%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b142073000191ac (Nordic TX) (all) (pres) (RX) 2026-12-05T14:32:19 1028.28 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1420730000034d (Nordic TX) (all) (temp) (RX) 2026-12-05T14:32:19 8.45°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1421a000002006 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:37:20 81.98%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1421a0000191b2 (Nordic TX) (all) (pres) (RX) 2026-12-05T14:37:20 1028.34 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1421a00000033f (Nordic TX) (all) (temp) (RX) 2026-12-05T14:37:20 8.31°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1422cd00002021 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:42:21 82.25%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1422cd000191ae (Nordic TX) (all) (pres) (RX) 2026-12-05T14:42:21 1028.30 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1422cd00000338 (Nordic TX) (all) (temp) (RX) 2026-12-05T14:42:21 8.24°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1423f90000201d (Nordic TX) (all) (humi) (RX) 2026-12-05T14:47:21 82.21%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1423f9000191a8 (Nordic TX) (all) (pres) (RX) 2026-12-05T14:47:21 1028.24 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1423f900000337 (Nordic TX) (all) (temp) (RX) 2026-12-05T14:47:21 8.23°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1425260000202e (Nordic TX) (all) (humi) (RX) 2026-12-05T14:52:22 82.38%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b142526000191aa (Nordic TX) (all) (pres) (RX) 2026-12-05T14:52:22 1028.26 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1425260000033b (Nordic TX) (all) (temp) (RX) 2026-12-05T14:52:22 8.27°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14265300002036 (Nordic TX) (all) (humi) (RX) 2026-12-05T14:57:23 82.46%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b142653000191ae (Nordic TX) (all) (pres) (RX) 2026-12-05T14:57:23 1028.30 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14265300000342 (Nordic TX) (all) (temp) (RX) 2026-12-05T14:57:23 8.34°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14277f00002026 (Nordic TX) (all) (humi) (RX) 2026-12-05T15:02:23 82.30%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14277f000191b1 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:02:23 1028.33 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14277f00000349 (Nordic TX) (all) (temp) (RX) 2026-12-05T15:02:23 8.41°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1428ac00002010 (Nordic TX) (all) (humi) (RX) 2026-12-05T15:07:24 82.08%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1428ac000191b2 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:07:24 1028.34 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1428ac00000350 (Nordic TX) (all) (temp) (RX) 2026-12-05T15:07:24 8.48°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1429d90000200e (Nordic TX) (all) (humi) (RX) 2026-12-05T15:12:25 82.06%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1429d9000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:12:25 1028.36 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1429d900000350 (Nordic TX) (all) (temp) (RX) 2026-12-05T15:12:25 8.48°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b142b050000200b (Nordic TX) (all) (humi) (RX) 2026-12-05T15:17:25 82.03%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b142b05000191b8 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:17:25 1028.40 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b142b0500000350 (Nordic TX) (all) (temp) (RX) 2026-12-05T15:17:25 8.48°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b142c3200002002 (Nordic TX) (all) (humi) (RX) 2026-12-05T15:22:26 81.94%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b142c32000191bd (Nordic TX) (all) (pres) (RX) 2026-12-05T15:22:26 1028.45 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b142c3200000354 (Nordic TX) (all) (temp) (RX) 2026-12-05T15:22:26 8.52°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b142d5f00001fff (Nordic TX) (all) (humi) (RX) 2026-12-05T15:27:27 81.91%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b142d5f000191c3 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:27:27 1028.51 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b142d5f00000355 (Nordic TX) (all) (temp) (RX) 2026-12-05T15:27:27 8.53°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b142e8c00002002 (Nordic TX) (all) (humi) (RX) 2026-12-05T15:32:28 81.94%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b142e8c000191c8 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:32:28 1028.56 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b142e8c0000035a (Nordic TX) (all) (temp) (RX) 2026-12-05T15:32:28 8.58°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b142fb800001fe8 (Nordic TX) (all) (humi) (RX) 2026-12-05T15:37:28 81.68%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b142fb8000191c8 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:37:28 1028.56 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b142fb800000360 (Nordic TX) (all) (temp) (RX) 2026-12-05T15:37:28 8.64°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1430e500001fe1 (Nordic TX) (all) (humi) (RX) 2026-12-05T15:42:29 81.61%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1430e5000191c2 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:42:29 1028.50 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1430e50000035c (Nordic TX) (all) (temp) (RX) 2026-12-05T15:42:29 8.60°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14321200001fee (Nordic TX) (all) (humi) (RX) 2026-12-05T15:47:30 81.74%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b143212000191c5 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:47:30 1028.53 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1432120000035c (Nordic TX) (all) (temp) (RX) 2026-12-05T15:47:30 8.60°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14333e00001feb (Nordic TX) (all) (humi) (RX) 2026-12-05T15:52:30 81.71%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14333e000191ca (Nordic TX) (all) (pres) (RX) 2026-12-05T15:52:30 1028.58 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14333e00000362 (Nordic TX) (all) (temp) (RX) 2026-12-05T15:52:30 8.66°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14346b00001fde (Nordic TX) (all) (humi) (RX) 2026-12-05T15:57:31 81.58%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14346b000191d4 (Nordic TX) (all) (pres) (RX) 2026-12-05T15:57:31 1028.68 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14346b0000036a (Nordic TX) (all) (temp) (RX) 2026-12-05T15:57:31 8.74°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14359800001fce (Nordic TX) (all) (humi) (RX) 2026-12-05T16:02:32 81.42%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b143598000191dc (Nordic TX) (all) (pres) (RX) 2026-12-05T16:02:32 1028.76 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1435980000036c (Nordic TX) (all) (temp) (RX) 2026-12-05T16:02:32 8.76°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1436c400001fd5 (Nordic TX) (all) (humi) (RX) 2026-12-05T16:07:32 81.49%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1436c4000191da (Nordic TX) (all) (pres) (RX) 2026-12-05T16:07:32 1028.74 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1436c40000036d (Nordic TX) (all) (temp) (RX) 2026-12-05T16:07:32 8.77°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1437f100001fea (Nordic TX) (all) (humi) (RX) 2026-12-05T16:12:33 81.70%
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1437f1000191d2 (Nordic TX) (all) (pres) (RX) 2026-12-05T16:12:33 1028.66 hPa
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1437f100000373 (Nordic TX) (all) (temp) (RX) 2026-12-05T16:12:33 8.83°C
[2026-12-07T15:26:29] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14391e00001ff0 (Nordic TX) (all) (humi) (RX) 2026-12-05T16:17:34 81.76%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14391e000191d5 (Nordic TX) (all) (pres) (RX) 2026-12-05T16:17:34 1028.69 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14391e00000382 (Nordic TX) (all) (temp) (RX) 2026-12-05T16:17:34 8.98°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b143a4a00001fd5 (Nordic TX) (all) (humi) (RX) 2026-12-05T16:22:34 81.49%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b143a4a000191ce (Nordic TX) (all) (pres) (RX) 2026-12-05T16:22:34 1028.62 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b143a4a0000038f (Nordic TX) (all) (temp) (RX) 2026-12-05T16:22:34 9.11°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b143b7700001fc7 (Nordic TX) (all) (humi) (RX) 2026-12-05T16:27:35 81.35%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b143b77000191cf (Nordic TX) (all) (pres) (RX) 2026-12-05T16:27:35 1028.63 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b143b7700000399 (Nordic TX) (all) (temp) (RX) 2026-12-05T16:27:35 9.21°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b143ca400001fbe (Nordic TX) (all) (humi) (RX) 2026-12-05T16:32:36 81.26%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b143ca4000191ce (Nordic TX) (all) (pres) (RX) 2026-12-05T16:32:36 1028.62 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b143ca40000039f (Nordic TX) (all) (temp) (RX) 2026-12-05T16:32:36 9.27°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b143dd100001faf (Nordic TX) (all) (humi) (RX) 2026-12-05T16:37:37 81.11%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b143dd1000191d2 (Nordic TX) (all) (pres) (RX) 2026-12-05T16:37:37 1028.66 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b143dd1000003a6 (Nordic TX) (all) (temp) (RX) 2026-12-05T16:37:37 9.34°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b143efd00001fbb (Nordic TX) (all) (humi) (RX) 2026-12-05T16:42:37 81.23%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b143efd000191d1 (Nordic TX) (all) (pres) (RX) 2026-12-05T16:42:37 1028.65 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b143efd000003b2 (Nordic TX) (all) (temp) (RX) 2026-12-05T16:42:37 9.46°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14402a00001fa4 (Nordic TX) (all) (humi) (RX) 2026-12-05T16:47:38 81.00%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14402a000191d7 (Nordic TX) (all) (pres) (RX) 2026-12-05T16:47:38 1028.71 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14402a000003c6 (Nordic TX) (all) (temp) (RX) 2026-12-05T16:47:38 9.66°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14415700001f8a (Nordic TX) (all) (humi) (RX) 2026-12-05T16:52:39 80.74%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144157000191da (Nordic TX) (all) (pres) (RX) 2026-12-05T16:52:39 1028.74 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b144157000003dd (Nordic TX) (all) (temp) (RX) 2026-12-05T16:52:39 9.89°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14428300001f6f (Nordic TX) (all) (humi) (RX) 2026-12-05T16:57:39 80.47%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144283000191df (Nordic TX) (all) (pres) (RX) 2026-12-05T16:57:39 1028.79 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b144283000003f8 (Nordic TX) (all) (temp) (RX) 2026-12-05T16:57:39 10.16°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1443b000001f49 (Nordic TX) (all) (humi) (RX) 2026-12-05T17:02:40 80.09%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1443b0000191e3 (Nordic TX) (all) (pres) (RX) 2026-12-05T17:02:40 1028.83 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1443b00000041c (Nordic TX) (all) (temp) (RX) 2026-12-05T17:02:40 10.52°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1444dd00001eed (Nordic TX) (all) (humi) (RX) 2026-12-05T17:07:41 79.17%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1444dd000191e2 (Nordic TX) (all) (pres) (RX) 2026-12-05T17:07:41 1028.82 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1444dd0000043b (Nordic TX) (all) (temp) (RX) 2026-12-05T17:07:41 10.83°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14460900001ead (Nordic TX) (all) (humi) (RX) 2026-12-05T17:12:41 78.53%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144609000191ec (Nordic TX) (all) (pres) (RX) 2026-12-05T17:12:41 1028.92 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14460900000456 (Nordic TX) (all) (temp) (RX) 2026-12-05T17:12:41 11.10°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14473600001e71 (Nordic TX) (all) (humi) (RX) 2026-12-05T17:17:42 77.93%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144736000191ee (Nordic TX) (all) (pres) (RX) 2026-12-05T17:17:42 1028.94 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14473600000460 (Nordic TX) (all) (temp) (RX) 2026-12-05T17:17:42 11.20°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14486300001e66 (Nordic TX) (all) (humi) (RX) 2026-12-05T17:22:43 77.82%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144863000191f3 (Nordic TX) (all) (pres) (RX) 2026-12-05T17:22:43 1028.99 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14486300000467 (Nordic TX) (all) (temp) (RX) 2026-12-05T17:22:43 11.27°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14498f00001e4f (Nordic TX) (all) (humi) (RX) 2026-12-05T17:27:43 77.59%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14498f000191f6 (Nordic TX) (all) (pres) (RX) 2026-12-05T17:27:43 1029.02 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14498f00000472 (Nordic TX) (all) (temp) (RX) 2026-12-05T17:27:43 11.38°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b144abc00001e42 (Nordic TX) (all) (humi) (RX) 2026-12-05T17:32:44 77.46%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144abc000191f7 (Nordic TX) (all) (pres) (RX) 2026-12-05T17:32:44 1029.03 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b144abc00000480 (Nordic TX) (all) (temp) (RX) 2026-12-05T17:32:44 11.52°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b144be900001e10 (Nordic TX) (all) (humi) (RX) 2026-12-05T17:37:45 76.96%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144be9000191f4 (Nordic TX) (all) (pres) (RX) 2026-12-05T17:37:45 1029.00 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b144be900000499 (Nordic TX) (all) (temp) (RX) 2026-12-05T17:37:45 11.77°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b144d1500001e06 (Nordic TX) (all) (humi) (RX) 2026-12-05T17:42:45 76.86%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144d15000191f7 (Nordic TX) (all) (pres) (RX) 2026-12-05T17:42:45 1029.03 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b144d15000004bd (Nordic TX) (all) (temp) (RX) 2026-12-05T17:42:45 12.13°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b144e4200001d82 (Nordic TX) (all) (humi) (RX) 2026-12-05T17:47:46 75.54%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144e42000191fa (Nordic TX) (all) (pres) (RX) 2026-12-05T17:47:46 1029.06 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b144e42000004ed (Nordic TX) (all) (temp) (RX) 2026-12-05T17:47:46 12.61°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b144f6f00001d0b (Nordic TX) (all) (humi) (RX) 2026-12-05T17:52:47 74.35%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b144f6f000191fb (Nordic TX) (all) (pres) (RX) 2026-12-05T17:52:47 1029.07 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b144f6f0000050c (Nordic TX) (all) (temp) (RX) 2026-12-05T17:52:47 12.92°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14509c00001ccf (Nordic TX) (all) (humi) (RX) 2026-12-05T17:57:48 73.75%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14509c000191fc (Nordic TX) (all) (pres) (RX) 2026-12-05T17:57:48 1029.08 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14509c00000529 (Nordic TX) (all) (temp) (RX) 2026-12-05T17:57:48 13.21°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1451c800001c63 (Nordic TX) (all) (humi) (RX) 2026-12-05T18:02:48 72.67%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1451c800019203 (Nordic TX) (all) (pres) (RX) 2026-12-05T18:02:48 1029.15 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1451c80000054d (Nordic TX) (all) (temp) (RX) 2026-12-05T18:02:48 13.57°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1452f500001c4a (Nordic TX) (all) (humi) (RX) 2026-12-05T18:07:49 72.42%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1452f500019208 (Nordic TX) (all) (pres) (RX) 2026-12-05T18:07:49 1029.20 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1452f500000555 (Nordic TX) (all) (temp) (RX) 2026-12-05T18:07:49 13.65°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14542200001bfe (Nordic TX) (all) (humi) (RX) 2026-12-05T18:12:50 71.66%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14542200019200 (Nordic TX) (all) (pres) (RX) 2026-12-05T18:12:50 1029.12 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b145422000005a1 (Nordic TX) (all) (temp) (RX) 2026-12-05T18:12:50 14.41°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14554e00001b76 (Nordic TX) (all) (humi) (RX) 2026-12-05T18:17:50 70.30%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14554e000191fc (Nordic TX) (all) (pres) (RX) 2026-12-05T18:17:50 1029.08 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14554e000005ca (Nordic TX) (all) (temp) (RX) 2026-12-05T18:17:50 14.82°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14567b00001b04 (Nordic TX) (all) (humi) (RX) 2026-12-05T18:22:51 69.16%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14567b000191f6 (Nordic TX) (all) (pres) (RX) 2026-12-05T18:22:51 1029.02 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14567b0000060f (Nordic TX) (all) (temp) (RX) 2026-12-05T18:22:51 15.51°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1457a800001ab0 (Nordic TX) (all) (humi) (RX) 2026-12-05T18:27:52 68.32%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1457a8000191f3 (Nordic TX) (all) (pres) (RX) 2026-12-05T18:27:52 1028.99 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1457a80000062e (Nordic TX) (all) (temp) (RX) 2026-12-05T18:27:52 15.82°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1458d400001a0c (Nordic TX) (all) (humi) (RX) 2026-12-05T18:32:52 66.68%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1458d4000191ec (Nordic TX) (all) (pres) (RX) 2026-12-05T18:32:52 1028.92 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1458d400000676 (Nordic TX) (all) (temp) (RX) 2026-12-05T18:32:52 16.54°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b145a01000019b9 (Nordic TX) (all) (humi) (RX) 2026-12-05T18:37:53 65.85%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b145a01000191e3 (Nordic TX) (all) (pres) (RX) 2026-12-05T18:37:53 1028.83 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b145a01000006b4 (Nordic TX) (all) (temp) (RX) 2026-12-05T18:37:53 17.16°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b145b2e00001897 (Nordic TX) (all) (humi) (RX) 2026-12-05T18:42:54 62.95%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b145b2e000191e6 (Nordic TX) (all) (pres) (RX) 2026-12-05T18:42:54 1028.86 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b145b2e000006ee (Nordic TX) (all) (temp) (RX) 2026-12-05T18:42:54 17.74°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b145c5a000018b6 (Nordic TX) (all) (humi) (RX) 2026-12-05T18:47:54 63.26%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b145c5a000191e7 (Nordic TX) (all) (pres) (RX) 2026-12-05T18:47:54 1028.87 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b145c5a000006ea (Nordic TX) (all) (temp) (RX) 2026-12-05T18:47:54 17.70°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b145d8700001815 (Nordic TX) (all) (humi) (RX) 2026-12-05T18:52:55 61.65%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b145d87000191de (Nordic TX) (all) (pres) (RX) 2026-12-05T18:52:55 1028.78 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b145d8700000733 (Nordic TX) (all) (temp) (RX) 2026-12-05T18:52:55 18.43°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b145eb400001759 (Nordic TX) (all) (humi) (RX) 2026-12-05T18:57:56 59.77%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b145eb4000191da (Nordic TX) (all) (pres) (RX) 2026-12-05T18:57:56 1028.74 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b145eb400000795 (Nordic TX) (all) (temp) (RX) 2026-12-05T18:57:56 19.41°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b145fe10000167a (Nordic TX) (all) (humi) (RX) 2026-12-05T19:02:57 57.54%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b145fe1000191d2 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:02:57 1028.66 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b145fe1000007f9 (Nordic TX) (all) (temp) (RX) 2026-12-05T19:02:57 20.41°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14610d000015d6 (Nordic TX) (all) (humi) (RX) 2026-12-05T19:07:57 55.90%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14610d000191d9 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:07:57 1028.73 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14610d0000082b (Nordic TX) (all) (temp) (RX) 2026-12-05T19:07:57 20.91°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14623a00001576 (Nordic TX) (all) (humi) (RX) 2026-12-05T19:12:58 54.94%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14623a000191d5 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:12:58 1028.69 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14623a0000082c (Nordic TX) (all) (temp) (RX) 2026-12-05T19:12:58 20.92°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1463670000153f (Nordic TX) (all) (humi) (RX) 2026-12-05T19:17:59 54.39%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b146367000191d3 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:17:59 1028.67 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1463670000081b (Nordic TX) (all) (temp) (RX) 2026-12-05T19:17:59 20.75°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1464930000151a (Nordic TX) (all) (humi) (RX) 2026-12-05T19:22:59 54.02%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b146493000191c9 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:22:59 1028.57 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14649300000806 (Nordic TX) (all) (temp) (RX) 2026-12-05T19:22:59 20.54°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1465c000001510 (Nordic TX) (all) (humi) (RX) 2026-12-05T19:28:00 53.92%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1465c0000191c9 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:28:00 1028.57 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1465c0000007fb (Nordic TX) (all) (temp) (RX) 2026-12-05T19:28:00 20.43°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1466ed000014c4 (Nordic TX) (all) (humi) (RX) 2026-12-05T19:33:01 53.16%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1466ed000191c8 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:33:01 1028.56 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1466ed000007f9 (Nordic TX) (all) (temp) (RX) 2026-12-05T19:33:01 20.41°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b146819000014c8 (Nordic TX) (all) (humi) (RX) 2026-12-05T19:38:01 53.20%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b146819000191c1 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:38:01 1028.49 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b146819000007f3 (Nordic TX) (all) (temp) (RX) 2026-12-05T19:38:01 20.35°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b146946000014a5 (Nordic TX) (all) (humi) (RX) 2026-12-05T19:43:02 52.85%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b146946000191b3 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:43:02 1028.35 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1469460000080f (Nordic TX) (all) (temp) (RX) 2026-12-05T19:43:02 20.63°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b146a730000147c (Nordic TX) (all) (humi) (RX) 2026-12-05T19:48:03 52.44%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b146a73000191ae (Nordic TX) (all) (pres) (RX) 2026-12-05T19:48:03 1028.30 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b146a730000081e (Nordic TX) (all) (temp) (RX) 2026-12-05T19:48:03 20.78°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b146b9f0000146f (Nordic TX) (all) (humi) (RX) 2026-12-05T19:53:03 52.31%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b146b9f000191a2 (Nordic TX) (all) (pres) (RX) 2026-12-05T19:53:03 1028.18 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b146b9f0000080a (Nordic TX) (all) (temp) (RX) 2026-12-05T19:53:03 20.58°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b146ccc00001473 (Nordic TX) (all) (humi) (RX) 2026-12-05T19:58:04 52.35%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b146ccc0001919b (Nordic TX) (all) (pres) (RX) 2026-12-05T19:58:04 1028.11 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b146ccc000007db (Nordic TX) (all) (temp) (RX) 2026-12-05T19:58:04 20.11°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b146df90000147f (Nordic TX) (all) (humi) (RX) 2026-12-05T20:03:05 52.47%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b146df900019194 (Nordic TX) (all) (pres) (RX) 2026-12-05T20:03:05 1028.04 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b146df9000007b3 (Nordic TX) (all) (temp) (RX) 2026-12-05T20:03:05 19.71°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b146f2600001476 (Nordic TX) (all) (humi) (RX) 2026-12-05T20:08:06 52.38%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b146f2600019190 (Nordic TX) (all) (pres) (RX) 2026-12-05T20:08:06 1028.00 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b146f26000007ab (Nordic TX) (all) (temp) (RX) 2026-12-05T20:08:06 19.63°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1470520000146e (Nordic TX) (all) (humi) (RX) 2026-12-05T20:13:06 52.30%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1470520001918f (Nordic TX) (all) (pres) (RX) 2026-12-05T20:13:06 1027.99 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b147052000007c3 (Nordic TX) (all) (temp) (RX) 2026-12-05T20:13:06 19.87°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14717f00001462 (Nordic TX) (all) (humi) (RX) 2026-12-05T20:18:07 52.18%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14717f00019188 (Nordic TX) (all) (pres) (RX) 2026-12-05T20:18:07 1027.92 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14717f000007e7 (Nordic TX) (all) (temp) (RX) 2026-12-05T20:18:07 20.23°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1472ac0000145b (Nordic TX) (all) (humi) (RX) 2026-12-05T20:23:08 52.11%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1472ac00019188 (Nordic TX) (all) (pres) (RX) 2026-12-05T20:23:08 1027.92 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1472ac000007f0 (Nordic TX) (all) (temp) (RX) 2026-12-05T20:23:08 20.32°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1473d80000147a (Nordic TX) (all) (humi) (RX) 2026-12-05T20:28:08 52.42%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1473d800019185 (Nordic TX) (all) (pres) (RX) 2026-12-05T20:28:08 1027.89 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1473d8000007cb (Nordic TX) (all) (temp) (RX) 2026-12-05T20:28:08 19.95°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1475050000149a (Nordic TX) (all) (humi) (RX) 2026-12-05T20:33:09 52.74%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1475050001917c (Nordic TX) (all) (pres) (RX) 2026-12-05T20:33:09 1027.80 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1475050000079c (Nordic TX) (all) (temp) (RX) 2026-12-05T20:33:09 19.48°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b147632000014c1 (Nordic TX) (all) (humi) (RX) 2026-12-05T20:38:10 53.13%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14763200019175 (Nordic TX) (all) (pres) (RX) 2026-12-05T20:38:10 1027.73 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1476320000076c (Nordic TX) (all) (temp) (RX) 2026-12-05T20:38:10 19.00°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14775e00001505 (Nordic TX) (all) (humi) (RX) 2026-12-05T20:43:10 53.81%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14775e0001916f (Nordic TX) (all) (pres) (RX) 2026-12-05T20:43:10 1027.67 hPa
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14775e00000746 (Nordic TX) (all) (temp) (RX) 2026-12-05T20:43:10 18.62°C
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14788b00001507 (Nordic TX) (all) (humi) (RX) 2026-12-05T20:48:11 53.83%
[2026-12-07T15:26:30] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14788b0001916e (Nordic TX) (all) (pres) (RX) 2026-12-05T20:48:11 1027.66 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14788b00000726 (Nordic TX) (all) (temp) (RX) 2026-12-05T20:48:11 18.30°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1479b80000153d (Nordic TX) (all) (humi) (RX) 2026-12-05T20:53:12 54.37%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1479b80001916b (Nordic TX) (all) (pres) (RX) 2026-12-05T20:53:12 1027.63 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1479b8000006ff (Nordic TX) (all) (temp) (RX) 2026-12-05T20:53:12 17.91°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b147ae400001578 (Nordic TX) (all) (humi) (RX) 2026-12-05T20:58:12 54.96%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b147ae400019170 (Nordic TX) (all) (pres) (RX) 2026-12-05T20:58:12 1027.68 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b147ae4000006d8 (Nordic TX) (all) (temp) (RX) 2026-12-05T20:58:12 17.52°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b147c11000015a0 (Nordic TX) (all) (humi) (RX) 2026-12-05T21:03:13 55.36%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b147c110001916c (Nordic TX) (all) (pres) (RX) 2026-12-05T21:03:13 1027.64 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b147c11000006b6 (Nordic TX) (all) (temp) (RX) 2026-12-05T21:03:13 17.18°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b147d3e000015be (Nordic TX) (all) (humi) (RX) 2026-12-05T21:08:14 55.66%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b147d3e0001916a (Nordic TX) (all) (pres) (RX) 2026-12-05T21:08:14 1027.62 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b147d3e00000695 (Nordic TX) (all) (temp) (RX) 2026-12-05T21:08:14 16.85°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b147e6b000015e9 (Nordic TX) (all) (humi) (RX) 2026-12-05T21:13:15 56.09%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b147e6b00019165 (Nordic TX) (all) (pres) (RX) 2026-12-05T21:13:15 1027.57 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b147e6b0000067b (Nordic TX) (all) (temp) (RX) 2026-12-05T21:13:15 16.59°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b147f9700001605 (Nordic TX) (all) (humi) (RX) 2026-12-05T21:18:15 56.37%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b147f9700019157 (Nordic TX) (all) (pres) (RX) 2026-12-05T21:18:15 1027.43 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b147f9700000674 (Nordic TX) (all) (temp) (RX) 2026-12-05T21:18:15 16.52°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1480c4000015fe (Nordic TX) (all) (humi) (RX) 2026-12-05T21:23:16 56.30%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1480c400019154 (Nordic TX) (all) (pres) (RX) 2026-12-05T21:23:16 1027.40 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1480c40000066e (Nordic TX) (all) (temp) (RX) 2026-12-05T21:23:16 16.46°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1481f100001600 (Nordic TX) (all) (humi) (RX) 2026-12-05T21:28:17 56.32%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1481f100019154 (Nordic TX) (all) (pres) (RX) 2026-12-05T21:28:17 1027.40 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1481f100000669 (Nordic TX) (all) (temp) (RX) 2026-12-05T21:28:17 16.41°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14831d00001604 (Nordic TX) (all) (humi) (RX) 2026-12-05T21:33:17 56.36%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14831d00019154 (Nordic TX) (all) (pres) (RX) 2026-12-05T21:33:17 1027.40 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14831d00000669 (Nordic TX) (all) (temp) (RX) 2026-12-05T21:33:17 16.41°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14844a0000160f (Nordic TX) (all) (humi) (RX) 2026-12-05T21:38:18 56.47%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14844a00019155 (Nordic TX) (all) (pres) (RX) 2026-12-05T21:38:18 1027.41 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14844a00000663 (Nordic TX) (all) (temp) (RX) 2026-12-05T21:38:18 16.35°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14857700001628 (Nordic TX) (all) (humi) (RX) 2026-12-05T21:43:19 56.72%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1485770001914e (Nordic TX) (all) (pres) (RX) 2026-12-05T21:43:19 1027.34 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1485770000065b (Nordic TX) (all) (temp) (RX) 2026-12-05T21:43:19 16.27°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1486a300001646 (Nordic TX) (all) (humi) (RX) 2026-12-05T21:48:19 57.02%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1486a300019150 (Nordic TX) (all) (pres) (RX) 2026-12-05T21:48:19 1027.36 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1486a300000656 (Nordic TX) (all) (temp) (RX) 2026-12-05T21:48:19 16.22°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1487d00000164c (Nordic TX) (all) (humi) (RX) 2026-12-05T21:53:20 57.08%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1487d000019154 (Nordic TX) (all) (pres) (RX) 2026-12-05T21:53:20 1027.40 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1487d000000653 (Nordic TX) (all) (temp) (RX) 2026-12-05T21:53:20 16.19°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1488fd00001660 (Nordic TX) (all) (humi) (RX) 2026-12-05T21:58:21 57.28%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1488fd00019152 (Nordic TX) (all) (pres) (RX) 2026-12-05T21:58:21 1027.38 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1488fd0000064d (Nordic TX) (all) (temp) (RX) 2026-12-05T21:58:21 16.13°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b148a2900001664 (Nordic TX) (all) (humi) (RX) 2026-12-05T22:03:21 57.32%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b148a290001914e (Nordic TX) (all) (pres) (RX) 2026-12-05T22:03:21 1027.34 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b148a290000063c (Nordic TX) (all) (temp) (RX) 2026-12-05T22:03:21 15.96°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b148b560000167f (Nordic TX) (all) (humi) (RX) 2026-12-05T22:08:22 57.59%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b148b560001914d (Nordic TX) (all) (pres) (RX) 2026-12-05T22:08:22 1027.33 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b148b5600000623 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:08:22 15.71°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b148c83000016b0 (Nordic TX) (all) (humi) (RX) 2026-12-05T22:13:23 58.08%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b148c830001914d (Nordic TX) (all) (pres) (RX) 2026-12-05T22:13:23 1027.33 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b148c8300000610 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:13:23 15.52°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b148daf000016c9 (Nordic TX) (all) (humi) (RX) 2026-12-05T22:18:23 58.33%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b148daf00019146 (Nordic TX) (all) (pres) (RX) 2026-12-05T22:18:23 1027.26 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b148daf000005f9 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:18:23 15.29°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b148edc000016fa (Nordic TX) (all) (humi) (RX) 2026-12-05T22:23:24 58.82%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b148edc0001914c (Nordic TX) (all) (pres) (RX) 2026-12-05T22:23:24 1027.32 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b148edc000005e0 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:23:24 15.04°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14900900001721 (Nordic TX) (all) (humi) (RX) 2026-12-05T22:28:25 59.21%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1490090001914c (Nordic TX) (all) (pres) (RX) 2026-12-05T22:28:25 1027.32 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b149009000005c8 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:28:25 14.80°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14913600001748 (Nordic TX) (all) (humi) (RX) 2026-12-05T22:33:26 59.60%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14913600019149 (Nordic TX) (all) (pres) (RX) 2026-12-05T22:33:26 1027.29 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b149136000005b0 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:33:26 14.56°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1492620000177b (Nordic TX) (all) (humi) (RX) 2026-12-05T22:38:26 60.11%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14926200019143 (Nordic TX) (all) (pres) (RX) 2026-12-05T22:38:26 1027.23 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14926200000597 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:38:26 14.31°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14938f000017a6 (Nordic TX) (all) (humi) (RX) 2026-12-05T22:43:27 60.54%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14938f00019145 (Nordic TX) (all) (pres) (RX) 2026-12-05T22:43:27 1027.25 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14938f00000583 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:43:27 14.11°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1494bc000017d2 (Nordic TX) (all) (humi) (RX) 2026-12-05T22:48:28 60.98%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1494bc00019142 (Nordic TX) (all) (pres) (RX) 2026-12-05T22:48:28 1027.22 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1494bc00000572 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:48:28 13.94°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1495e8000017f9 (Nordic TX) (all) (humi) (RX) 2026-12-05T22:53:28 61.37%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1495e800019143 (Nordic TX) (all) (pres) (RX) 2026-12-05T22:53:28 1027.23 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1495e800000560 (Nordic TX) (all) (temp) (RX) 2026-12-05T22:53:28 13.76°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14971500001822 (Nordic TX) (all) (humi) (RX) 2026-12-05T22:58:29 61.78%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14971500019144 (Nordic TX) (all) (pres) (RX) 2026-12-05T22:58:29 1027.24 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1497150000054b (Nordic TX) (all) (temp) (RX) 2026-12-05T22:58:29 13.55°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14984200001855 (Nordic TX) (all) (humi) (RX) 2026-12-05T23:03:30 62.29%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14984200019140 (Nordic TX) (all) (pres) (RX) 2026-12-05T23:03:30 1027.20 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1498420000053a (Nordic TX) (all) (temp) (RX) 2026-12-05T23:03:30 13.38°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14996e0000187d (Nordic TX) (all) (humi) (RX) 2026-12-05T23:08:30 62.69%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14996e0001913f (Nordic TX) (all) (pres) (RX) 2026-12-05T23:08:30 1027.19 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14996e00000529 (Nordic TX) (all) (temp) (RX) 2026-12-05T23:08:30 13.21°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b149a9b000018a6 (Nordic TX) (all) (humi) (RX) 2026-12-05T23:13:31 63.10%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b149a9b0001913d (Nordic TX) (all) (pres) (RX) 2026-12-05T23:13:31 1027.17 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b149a9b0000051a (Nordic TX) (all) (temp) (RX) 2026-12-05T23:13:31 13.06°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b149bc8000018cc (Nordic TX) (all) (humi) (RX) 2026-12-05T23:18:32 63.48%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b149bc800019137 (Nordic TX) (all) (pres) (RX) 2026-12-05T23:18:32 1027.11 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b149bc80000050d (Nordic TX) (all) (temp) (RX) 2026-12-05T23:18:32 12.93°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b149cf400001935 (Nordic TX) (all) (humi) (RX) 2026-12-05T23:23:32 64.53%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b149cf400019135 (Nordic TX) (all) (pres) (RX) 2026-12-05T23:23:32 1027.09 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b149cf400000503 (Nordic TX) (all) (temp) (RX) 2026-12-05T23:23:32 12.83°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b149e210000191d (Nordic TX) (all) (humi) (RX) 2026-12-05T23:28:33 64.29%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b149e2100019136 (Nordic TX) (all) (pres) (RX) 2026-12-05T23:28:33 1027.10 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b149e21000004f9 (Nordic TX) (all) (temp) (RX) 2026-12-05T23:28:33 12.73°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b149f4e00001949 (Nordic TX) (all) (humi) (RX) 2026-12-05T23:33:34 64.73%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b149f4e00019137 (Nordic TX) (all) (pres) (RX) 2026-12-05T23:33:34 1027.11 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b149f4e000004e4 (Nordic TX) (all) (temp) (RX) 2026-12-05T23:33:34 12.52°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14a07b00001974 (Nordic TX) (all) (humi) (RX) 2026-12-05T23:38:35 65.16%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14a07b00019139 (Nordic TX) (all) (pres) (RX) 2026-12-05T23:38:35 1027.13 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14a07b000004ce (Nordic TX) (all) (temp) (RX) 2026-12-05T23:38:35 12.30°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14a1a7000019a4 (Nordic TX) (all) (humi) (RX) 2026-12-05T23:43:35 65.64%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14a1a700019137 (Nordic TX) (all) (pres) (RX) 2026-12-05T23:43:35 1027.11 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14a1a7000004b7 (Nordic TX) (all) (temp) (RX) 2026-12-05T23:43:35 12.07°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14a2d4000019d9 (Nordic TX) (all) (humi) (RX) 2026-12-05T23:48:36 66.17%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14a2d40001912d (Nordic TX) (all) (pres) (RX) 2026-12-05T23:48:36 1027.01 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14a2d4000004a3 (Nordic TX) (all) (temp) (RX) 2026-12-05T23:48:36 11.87°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14a401000019fe (Nordic TX) (all) (humi) (RX) 2026-12-05T23:53:37 66.54%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14a40100019129 (Nordic TX) (all) (pres) (RX) 2026-12-05T23:53:37 1026.97 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14a4010000048e (Nordic TX) (all) (temp) (RX) 2026-12-05T23:53:37 11.66°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14a52d00001a37 (Nordic TX) (all) (humi) (RX) 2026-12-05T23:58:37 67.11%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14a52d00019124 (Nordic TX) (all) (pres) (RX) 2026-12-05T23:58:37 1026.92 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14a52d00000477 (Nordic TX) (all) (temp) (RX) 2026-12-05T23:58:37 11.43°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14a65a00001a6b (Nordic TX) (all) (humi) (RX) 2026-12-06T00:03:38 67.63%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14a65a0001911e (Nordic TX) (all) (pres) (RX) 2026-12-06T00:03:38 1026.86 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14a65a00000465 (Nordic TX) (all) (temp) (RX) 2026-12-06T00:03:38 11.25°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14a78700001a94 (Nordic TX) (all) (humi) (RX) 2026-12-06T00:08:39 68.04%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14a7870001910f (Nordic TX) (all) (pres) (RX) 2026-12-06T00:08:39 1026.71 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14a7870000044e (Nordic TX) (all) (temp) (RX) 2026-12-06T00:08:39 11.02°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14a8b300001ac9 (Nordic TX) (all) (humi) (RX) 2026-12-06T00:13:39 68.57%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14a8b300019108 (Nordic TX) (all) (pres) (RX) 2026-12-06T00:13:39 1026.64 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14a8b30000043b (Nordic TX) (all) (temp) (RX) 2026-12-06T00:13:39 10.83°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14a9e000001b0a (Nordic TX) (all) (humi) (RX) 2026-12-06T00:18:40 69.22%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14a9e000019105 (Nordic TX) (all) (pres) (RX) 2026-12-06T00:18:40 1026.61 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14a9e000000428 (Nordic TX) (all) (temp) (RX) 2026-12-06T00:18:40 10.64°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ab0d00001b32 (Nordic TX) (all) (humi) (RX) 2026-12-06T00:23:41 69.62%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ab0d00019106 (Nordic TX) (all) (pres) (RX) 2026-12-06T00:23:41 1026.62 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ab0d0000041c (Nordic TX) (all) (temp) (RX) 2026-12-06T00:23:41 10.52°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ac3900001b51 (Nordic TX) (all) (humi) (RX) 2026-12-06T00:28:41 69.93%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ac3900019118 (Nordic TX) (all) (pres) (RX) 2026-12-06T00:28:41 1026.80 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ac3900000412 (Nordic TX) (all) (temp) (RX) 2026-12-06T00:28:41 10.42°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ad6600001b6f (Nordic TX) (all) (humi) (RX) 2026-12-06T00:33:42 70.23%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ad6600019115 (Nordic TX) (all) (pres) (RX) 2026-12-06T00:33:42 1026.77 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ad6600000404 (Nordic TX) (all) (temp) (RX) 2026-12-06T00:33:42 10.28°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ae9300001b7f (Nordic TX) (all) (humi) (RX) 2026-12-06T00:38:43 70.39%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ae9300019111 (Nordic TX) (all) (pres) (RX) 2026-12-06T00:38:43 1026.73 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ae93000003f1 (Nordic TX) (all) (temp) (RX) 2026-12-06T00:38:43 10.09°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14afc000001bc1 (Nordic TX) (all) (humi) (RX) 2026-12-06T00:43:44 71.05%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14afc00001911b (Nordic TX) (all) (pres) (RX) 2026-12-06T00:43:44 1026.83 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14afc0000003dc (Nordic TX) (all) (temp) (RX) 2026-12-06T00:43:44 9.88°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14b0ec00001be3 (Nordic TX) (all) (humi) (RX) 2026-12-06T00:48:44 71.39%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14b0ec00019118 (Nordic TX) (all) (pres) (RX) 2026-12-06T00:48:44 1026.80 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14b0ec000003cd (Nordic TX) (all) (temp) (RX) 2026-12-06T00:48:44 9.73°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14b21900001c13 (Nordic TX) (all) (humi) (RX) 2026-12-06T00:53:45 71.87%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14b21900019116 (Nordic TX) (all) (pres) (RX) 2026-12-06T00:53:45 1026.78 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14b219000003bb (Nordic TX) (all) (temp) (RX) 2026-12-06T00:53:45 9.55°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14b34600001c22 (Nordic TX) (all) (humi) (RX) 2026-12-06T00:58:46 72.02%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14b34600019114 (Nordic TX) (all) (pres) (RX) 2026-12-06T00:58:46 1026.76 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14b346000003b4 (Nordic TX) (all) (temp) (RX) 2026-12-06T00:58:46 9.48°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14b47200001c4b (Nordic TX) (all) (humi) (RX) 2026-12-06T01:03:46 72.43%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14b47200019118 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:03:46 1026.80 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14b472000003a6 (Nordic TX) (all) (temp) (RX) 2026-12-06T01:03:46 9.34°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14b59f00001c66 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:08:47 72.70%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14b59f00019118 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:08:47 1026.80 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14b59f0000039b (Nordic TX) (all) (temp) (RX) 2026-12-06T01:08:47 9.23°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14b6cc00001cb1 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:13:48 73.45%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14b6cc00019119 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:13:48 1026.81 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14b6cc00000390 (Nordic TX) (all) (temp) (RX) 2026-12-06T01:13:48 9.12°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14b7f800001ce3 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:18:48 73.95%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14b7f80001911e (Nordic TX) (all) (pres) (RX) 2026-12-06T01:18:48 1026.86 hPa
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14b7f80000038b (Nordic TX) (all) (temp) (RX) 2026-12-06T01:18:48 9.07°C
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14b92500001cd5 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:23:49 73.81%
[2026-12-07T15:26:31] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14b92500019128 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:23:49 1026.96 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14b92500000384 (Nordic TX) (all) (temp) (RX) 2026-12-06T01:23:49 9.00°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ba5200001cf7 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:28:50 74.15%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ba5200019129 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:28:50 1026.97 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ba520000037f (Nordic TX) (all) (temp) (RX) 2026-12-06T01:28:50 8.95°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14bb7e00001d10 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:33:50 74.40%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14bb7e00019124 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:33:50 1026.92 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14bb7e0000037c (Nordic TX) (all) (temp) (RX) 2026-12-06T01:33:50 8.92°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14bcab00001d4b (Nordic TX) (all) (humi) (RX) 2026-12-06T01:38:51 74.99%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14bcab00019127 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:38:51 1026.95 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14bcab0000037f (Nordic TX) (all) (temp) (RX) 2026-12-06T01:38:51 8.95°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14bdd800001d33 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:43:52 74.75%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14bdd80001912a (Nordic TX) (all) (pres) (RX) 2026-12-06T01:43:52 1026.98 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14bdd80000037c (Nordic TX) (all) (temp) (RX) 2026-12-06T01:43:52 8.92°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14bf0500001d43 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:48:53 74.91%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14bf0500019126 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:48:53 1026.94 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14bf0500000374 (Nordic TX) (all) (temp) (RX) 2026-12-06T01:48:53 8.84°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14c03100001d48 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:53:53 74.96%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14c03100019119 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:53:53 1026.81 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14c0310000036b (Nordic TX) (all) (temp) (RX) 2026-12-06T01:53:53 8.75°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14c15e00001d56 (Nordic TX) (all) (humi) (RX) 2026-12-06T01:58:54 75.10%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14c15e00019117 (Nordic TX) (all) (pres) (RX) 2026-12-06T01:58:54 1026.79 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14c15e0000035f (Nordic TX) (all) (temp) (RX) 2026-12-06T01:58:54 8.63°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14c28b00001d7a (Nordic TX) (all) (humi) (RX) 2026-12-06T02:03:55 75.46%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14c28b0001911b (Nordic TX) (all) (pres) (RX) 2026-12-06T02:03:55 1026.83 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14c28b00000356 (Nordic TX) (all) (temp) (RX) 2026-12-06T02:03:55 8.54°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14c3b700001d85 (Nordic TX) (all) (humi) (RX) 2026-12-06T02:08:55 75.57%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14c3b70001911b (Nordic TX) (all) (pres) (RX) 2026-12-06T02:08:55 1026.83 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14c3b70000034f (Nordic TX) (all) (temp) (RX) 2026-12-06T02:08:55 8.47°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14c4e400001da6 (Nordic TX) (all) (humi) (RX) 2026-12-06T02:13:56 75.90%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14c4e400019119 (Nordic TX) (all) (pres) (RX) 2026-12-06T02:13:56 1026.81 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14c4e400000349 (Nordic TX) (all) (temp) (RX) 2026-12-06T02:13:56 8.41°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14c61100001dc2 (Nordic TX) (all) (humi) (RX) 2026-12-06T02:18:57 76.18%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14c6110001911f (Nordic TX) (all) (pres) (RX) 2026-12-06T02:18:57 1026.87 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14c61100000345 (Nordic TX) (all) (temp) (RX) 2026-12-06T02:18:57 8.37°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14c73d00001dc1 (Nordic TX) (all) (humi) (RX) 2026-12-06T02:23:57 76.17%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14c73d0001911a (Nordic TX) (all) (pres) (RX) 2026-12-06T02:23:57 1026.82 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14c73d00000342 (Nordic TX) (all) (temp) (RX) 2026-12-06T02:23:57 8.34°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14c86a00001dd8 (Nordic TX) (all) (humi) (RX) 2026-12-06T02:28:58 76.40%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14c86a00019119 (Nordic TX) (all) (pres) (RX) 2026-12-06T02:28:58 1026.81 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14c86a0000033d (Nordic TX) (all) (temp) (RX) 2026-12-06T02:28:58 8.29°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14c99700001de5 (Nordic TX) (all) (humi) (RX) 2026-12-06T02:33:59 76.53%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14c99700019122 (Nordic TX) (all) (pres) (RX) 2026-12-06T02:33:59 1026.90 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14c99700000339 (Nordic TX) (all) (temp) (RX) 2026-12-06T02:33:59 8.25°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14cac300001df2 (Nordic TX) (all) (humi) (RX) 2026-12-06T02:38:59 76.66%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14cac300019116 (Nordic TX) (all) (pres) (RX) 2026-12-06T02:38:59 1026.78 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14cac300000334 (Nordic TX) (all) (temp) (RX) 2026-12-06T02:38:59 8.20°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14cbf000001e19 (Nordic TX) (all) (humi) (RX) 2026-12-06T02:44:00 77.05%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14cbf000019113 (Nordic TX) (all) (pres) (RX) 2026-12-06T02:44:00 1026.75 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14cbf000000331 (Nordic TX) (all) (temp) (RX) 2026-12-06T02:44:00 8.17°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14cd1d00001e1e (Nordic TX) (all) (humi) (RX) 2026-12-06T02:49:01 77.10%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14cd1d00019110 (Nordic TX) (all) (pres) (RX) 2026-12-06T02:49:01 1026.72 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14cd1d0000032f (Nordic TX) (all) (temp) (RX) 2026-12-06T02:49:01 8.15°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ce4900001e2e (Nordic TX) (all) (humi) (RX) 2026-12-06T02:54:01 77.26%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ce4900019108 (Nordic TX) (all) (pres) (RX) 2026-12-06T02:54:01 1026.64 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ce490000032d (Nordic TX) (all) (temp) (RX) 2026-12-06T02:54:01 8.13°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14cf7600001e46 (Nordic TX) (all) (humi) (RX) 2026-12-06T02:59:02 77.50%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14cf7600019106 (Nordic TX) (all) (pres) (RX) 2026-12-06T02:59:02 1026.62 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14cf760000032d (Nordic TX) (all) (temp) (RX) 2026-12-06T02:59:02 8.13°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14d0a300001e46 (Nordic TX) (all) (humi) (RX) 2026-12-06T03:04:03 77.50%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14d0a300019102 (Nordic TX) (all) (pres) (RX) 2026-12-06T03:04:03 1026.58 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14d0a30000032e (Nordic TX) (all) (temp) (RX) 2026-12-06T03:04:03 8.14°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14d1d000001e53 (Nordic TX) (all) (humi) (RX) 2026-12-06T03:09:04 77.63%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14d1d000019101 (Nordic TX) (all) (pres) (RX) 2026-12-06T03:09:04 1026.57 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14d1d00000032e (Nordic TX) (all) (temp) (RX) 2026-12-06T03:09:04 8.14°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14d2fc00001e5b (Nordic TX) (all) (humi) (RX) 2026-12-06T03:14:04 77.71%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14d2fc00019107 (Nordic TX) (all) (pres) (RX) 2026-12-06T03:14:04 1026.63 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14d2fc0000032f (Nordic TX) (all) (temp) (RX) 2026-12-06T03:14:04 8.15°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14d42900001e41 (Nordic TX) (all) (humi) (RX) 2026-12-06T03:19:05 77.45%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14d42900019100 (Nordic TX) (all) (pres) (RX) 2026-12-06T03:19:05 1026.56 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14d42900000330 (Nordic TX) (all) (temp) (RX) 2026-12-06T03:19:05 8.16°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14d55600001e42 (Nordic TX) (all) (humi) (RX) 2026-12-06T03:24:06 77.46%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14d55600019102 (Nordic TX) (all) (pres) (RX) 2026-12-06T03:24:06 1026.58 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14d5560000032e (Nordic TX) (all) (temp) (RX) 2026-12-06T03:24:06 8.14°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14d68200001e3a (Nordic TX) (all) (humi) (RX) 2026-12-06T03:29:06 77.38%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14d68200019103 (Nordic TX) (all) (pres) (RX) 2026-12-06T03:29:06 1026.59 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14d6820000032f (Nordic TX) (all) (temp) (RX) 2026-12-06T03:29:06 8.15°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14d7af00001e3b (Nordic TX) (all) (humi) (RX) 2026-12-06T03:34:07 77.39%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14d7af00019100 (Nordic TX) (all) (pres) (RX) 2026-12-06T03:34:07 1026.56 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14d7af00000332 (Nordic TX) (all) (temp) (RX) 2026-12-06T03:34:07 8.18°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14d8dc00001e4c (Nordic TX) (all) (humi) (RX) 2026-12-06T03:39:08 77.56%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14d8dc00019103 (Nordic TX) (all) (pres) (RX) 2026-12-06T03:39:08 1026.59 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14d8dc00000334 (Nordic TX) (all) (temp) (RX) 2026-12-06T03:39:08 8.20°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14da0800001e44 (Nordic TX) (all) (humi) (RX) 2026-12-06T03:44:08 77.48%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14da08000190fe (Nordic TX) (all) (pres) (RX) 2026-12-06T03:44:08 1026.54 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14da0800000337 (Nordic TX) (all) (temp) (RX) 2026-12-06T03:44:08 8.23°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14db3500001e4a (Nordic TX) (all) (humi) (RX) 2026-12-06T03:49:09 77.54%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14db35000190fd (Nordic TX) (all) (pres) (RX) 2026-12-06T03:49:09 1026.53 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14db3500000339 (Nordic TX) (all) (temp) (RX) 2026-12-06T03:49:09 8.25°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14dc6200001e42 (Nordic TX) (all) (humi) (RX) 2026-12-06T03:54:10 77.46%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14dc62000190fd (Nordic TX) (all) (pres) (RX) 2026-12-06T03:54:10 1026.53 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14dc620000033e (Nordic TX) (all) (temp) (RX) 2026-12-06T03:54:10 8.30°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14dd8e00001e31 (Nordic TX) (all) (humi) (RX) 2026-12-06T03:59:10 77.29%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14dd8e00019100 (Nordic TX) (all) (pres) (RX) 2026-12-06T03:59:10 1026.56 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14dd8e0000033f (Nordic TX) (all) (temp) (RX) 2026-12-06T03:59:10 8.31°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14debb00001e36 (Nordic TX) (all) (humi) (RX) 2026-12-06T04:04:11 77.34%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14debb000190fd (Nordic TX) (all) (pres) (RX) 2026-12-06T04:04:11 1026.53 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14debb00000342 (Nordic TX) (all) (temp) (RX) 2026-12-06T04:04:11 8.34°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14dfe800001e2c (Nordic TX) (all) (humi) (RX) 2026-12-06T04:09:12 77.24%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14dfe8000190fa (Nordic TX) (all) (pres) (RX) 2026-12-06T04:09:12 1026.50 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14dfe800000342 (Nordic TX) (all) (temp) (RX) 2026-12-06T04:09:12 8.34°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14e11500001e29 (Nordic TX) (all) (humi) (RX) 2026-12-06T04:14:13 77.21%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14e115000190fa (Nordic TX) (all) (pres) (RX) 2026-12-06T04:14:13 1026.50 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14e1150000033c (Nordic TX) (all) (temp) (RX) 2026-12-06T04:14:13 8.28°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14e24100001e2b (Nordic TX) (all) (humi) (RX) 2026-12-06T04:19:13 77.23%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14e241000190fb (Nordic TX) (all) (pres) (RX) 2026-12-06T04:19:13 1026.51 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14e24100000339 (Nordic TX) (all) (temp) (RX) 2026-12-06T04:19:13 8.25°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14e36e00001e2c (Nordic TX) (all) (humi) (RX) 2026-12-06T04:24:14 77.24%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14e36e000190fd (Nordic TX) (all) (pres) (RX) 2026-12-06T04:24:14 1026.53 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14e36e00000333 (Nordic TX) (all) (temp) (RX) 2026-12-06T04:24:14 8.19°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14e49b00001e26 (Nordic TX) (all) (humi) (RX) 2026-12-06T04:29:15 77.18%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14e49b00019102 (Nordic TX) (all) (pres) (RX) 2026-12-06T04:29:15 1026.58 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14e49b00000330 (Nordic TX) (all) (temp) (RX) 2026-12-06T04:29:15 8.16°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14e5c700001e2d (Nordic TX) (all) (humi) (RX) 2026-12-06T04:34:15 77.25%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14e5c7000190fe (Nordic TX) (all) (pres) (RX) 2026-12-06T04:34:15 1026.54 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14e5c70000032a (Nordic TX) (all) (temp) (RX) 2026-12-06T04:34:15 8.10°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14e6f400001e23 (Nordic TX) (all) (humi) (RX) 2026-12-06T04:39:16 77.15%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14e6f4000190fc (Nordic TX) (all) (pres) (RX) 2026-12-06T04:39:16 1026.52 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14e6f400000325 (Nordic TX) (all) (temp) (RX) 2026-12-06T04:39:16 8.05°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14e82100001e2b (Nordic TX) (all) (humi) (RX) 2026-12-06T04:44:17 77.23%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14e821000190fa (Nordic TX) (all) (pres) (RX) 2026-12-06T04:44:17 1026.50 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14e8210000031f (Nordic TX) (all) (temp) (RX) 2026-12-06T04:44:17 7.99°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14e94d00001e30 (Nordic TX) (all) (humi) (RX) 2026-12-06T04:49:17 77.28%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14e94d000190f5 (Nordic TX) (all) (pres) (RX) 2026-12-06T04:49:17 1026.45 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14e94d00000318 (Nordic TX) (all) (temp) (RX) 2026-12-06T04:49:17 7.92°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ea7a00001e35 (Nordic TX) (all) (humi) (RX) 2026-12-06T04:54:18 77.33%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ea7a000190f5 (Nordic TX) (all) (pres) (RX) 2026-12-06T04:54:18 1026.45 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ea7a00000312 (Nordic TX) (all) (temp) (RX) 2026-12-06T04:54:18 7.86°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14eba700001e3b (Nordic TX) (all) (humi) (RX) 2026-12-06T04:59:19 77.39%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14eba7000190e5 (Nordic TX) (all) (pres) (RX) 2026-12-06T04:59:19 1026.29 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14eba70000030d (Nordic TX) (all) (temp) (RX) 2026-12-06T04:59:19 7.81°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ecd300001e4c (Nordic TX) (all) (humi) (RX) 2026-12-06T05:04:19 77.56%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ecd3000190e2 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:04:19 1026.26 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ecd300000308 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:04:19 7.76°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ee0000001e51 (Nordic TX) (all) (humi) (RX) 2026-12-06T05:09:20 77.61%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ee00000190e1 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:09:20 1026.25 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ee0000000302 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:09:20 7.70°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ef2d00001e5a (Nordic TX) (all) (humi) (RX) 2026-12-06T05:14:21 77.70%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ef2d000190dd (Nordic TX) (all) (pres) (RX) 2026-12-06T05:14:21 1026.21 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ef2d000002fd (Nordic TX) (all) (temp) (RX) 2026-12-06T05:14:21 7.65°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14f05a00001e5f (Nordic TX) (all) (humi) (RX) 2026-12-06T05:19:22 77.75%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14f05a000190d8 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:19:22 1026.16 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14f05a000002fb (Nordic TX) (all) (temp) (RX) 2026-12-06T05:19:22 7.63°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14f18600001e73 (Nordic TX) (all) (humi) (RX) 2026-12-06T05:24:22 77.95%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14f186000190d5 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:24:22 1026.13 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14f186000002f8 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:24:22 7.60°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14f2b300001e70 (Nordic TX) (all) (humi) (RX) 2026-12-06T05:29:23 77.92%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14f2b3000190d5 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:29:23 1026.13 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14f2b3000002f4 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:29:23 7.56°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14f3e000001e71 (Nordic TX) (all) (humi) (RX) 2026-12-06T05:34:24 77.93%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14f3e0000190d7 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:34:24 1026.15 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14f3e0000002f3 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:34:24 7.55°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14f50c00001e82 (Nordic TX) (all) (humi) (RX) 2026-12-06T05:39:24 78.10%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14f50c000190d5 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:39:24 1026.13 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14f50c000002f2 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:39:24 7.54°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14f63900001e7f (Nordic TX) (all) (humi) (RX) 2026-12-06T05:44:25 78.07%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14f639000190d5 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:44:25 1026.13 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14f639000002f3 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:44:25 7.55°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14f76600001e7d (Nordic TX) (all) (humi) (RX) 2026-12-06T05:49:26 78.05%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14f766000190d7 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:49:26 1026.15 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14f766000002f3 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:49:26 7.55°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14f89200001e82 (Nordic TX) (all) (humi) (RX) 2026-12-06T05:54:26 78.10%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14f892000190d3 (Nordic TX) (all) (pres) (RX) 2026-12-06T05:54:26 1026.11 hPa
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14f892000002f3 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:54:26 7.55°C
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14f9bf00001e84 (Nordic TX) (all) (humi) (RX) 2026-12-06T05:59:27 78.12%
[2026-12-07T15:26:32] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14f9bf000190cc (Nordic TX) (all) (pres) (RX) 2026-12-06T05:59:27 1026.04 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14f9bf000002f6 (Nordic TX) (all) (temp) (RX) 2026-12-06T05:59:27 7.58°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14faec00001e7b (Nordic TX) (all) (humi) (RX) 2026-12-06T06:04:28 78.03%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14faec000190d1 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:04:28 1026.09 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14faec000002f6 (Nordic TX) (all) (temp) (RX) 2026-12-06T06:04:28 7.58°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14fc1800001e77 (Nordic TX) (all) (humi) (RX) 2026-12-06T06:09:28 77.99%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14fc18000190cc (Nordic TX) (all) (pres) (RX) 2026-12-06T06:09:28 1026.04 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14fc18000002fa (Nordic TX) (all) (temp) (RX) 2026-12-06T06:09:28 7.62°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14fd4500001e97 (Nordic TX) (all) (humi) (RX) 2026-12-06T06:14:29 78.31%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14fd45000190c7 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:14:29 1025.99 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14fd450000030c (Nordic TX) (all) (temp) (RX) 2026-12-06T06:14:29 7.80°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14fe7200001e6f (Nordic TX) (all) (humi) (RX) 2026-12-06T06:19:30 77.91%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14fe72000190c5 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:19:30 1025.97 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14fe720000030c (Nordic TX) (all) (temp) (RX) 2026-12-06T06:19:30 7.80°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b14ff9f00001e6c (Nordic TX) (all) (humi) (RX) 2026-12-06T06:24:31 77.88%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b14ff9f000190be (Nordic TX) (all) (pres) (RX) 2026-12-06T06:24:31 1025.90 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b14ff9f00000305 (Nordic TX) (all) (temp) (RX) 2026-12-06T06:24:31 7.73°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1500cb00001e74 (Nordic TX) (all) (humi) (RX) 2026-12-06T06:29:31 77.96%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1500cb000190c5 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:29:31 1025.97 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1500cb000002fb (Nordic TX) (all) (temp) (RX) 2026-12-06T06:29:31 7.63°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1501f800001e88 (Nordic TX) (all) (humi) (RX) 2026-12-06T06:34:32 78.16%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1501f8000190c4 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:34:32 1025.96 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1501f8000002f3 (Nordic TX) (all) (temp) (RX) 2026-12-06T06:34:32 7.55°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15032500001e94 (Nordic TX) (all) (humi) (RX) 2026-12-06T06:39:33 78.28%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b150325000190c3 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:39:33 1025.95 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b150325000002ed (Nordic TX) (all) (temp) (RX) 2026-12-06T06:39:33 7.49°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15045100001ea3 (Nordic TX) (all) (humi) (RX) 2026-12-06T06:44:33 78.43%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b150451000190c3 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:44:33 1025.95 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b150451000002e9 (Nordic TX) (all) (temp) (RX) 2026-12-06T06:44:33 7.45°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15057e00001eae (Nordic TX) (all) (humi) (RX) 2026-12-06T06:49:34 78.54%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15057e000190c1 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:49:34 1025.93 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15057e000002e6 (Nordic TX) (all) (temp) (RX) 2026-12-06T06:49:34 7.42°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1506ab00001ec7 (Nordic TX) (all) (humi) (RX) 2026-12-06T06:54:35 78.79%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1506ab000190c1 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:54:35 1025.93 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1506ab000002e5 (Nordic TX) (all) (temp) (RX) 2026-12-06T06:54:35 7.41°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1507d700001ecd (Nordic TX) (all) (humi) (RX) 2026-12-06T06:59:35 78.85%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1507d7000190c3 (Nordic TX) (all) (pres) (RX) 2026-12-06T06:59:35 1025.95 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1507d7000002e5 (Nordic TX) (all) (temp) (RX) 2026-12-06T06:59:35 7.41°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15090400001ee5 (Nordic TX) (all) (humi) (RX) 2026-12-06T07:04:36 79.09%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b150904000190bd (Nordic TX) (all) (pres) (RX) 2026-12-06T07:04:36 1025.89 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b150904000002e5 (Nordic TX) (all) (temp) (RX) 2026-12-06T07:04:36 7.41°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b150a3100001ef2 (Nordic TX) (all) (humi) (RX) 2026-12-06T07:09:37 79.22%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b150a31000190b1 (Nordic TX) (all) (pres) (RX) 2026-12-06T07:09:37 1025.77 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b150a31000002e5 (Nordic TX) (all) (temp) (RX) 2026-12-06T07:09:37 7.41°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b150b5d00001ef2 (Nordic TX) (all) (humi) (RX) 2026-12-06T07:14:37 79.22%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b150b5d000190b1 (Nordic TX) (all) (pres) (RX) 2026-12-06T07:14:37 1025.77 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b150b5d000002e6 (Nordic TX) (all) (temp) (RX) 2026-12-06T07:14:37 7.42°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b150c8a00001f00 (Nordic TX) (all) (humi) (RX) 2026-12-06T07:19:38 79.36%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b150c8a000190af (Nordic TX) (all) (pres) (RX) 2026-12-06T07:19:38 1025.75 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b150c8a000002eb (Nordic TX) (all) (temp) (RX) 2026-12-06T07:19:38 7.47°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b150db700001ef5 (Nordic TX) (all) (humi) (RX) 2026-12-06T07:24:39 79.25%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b150db7000190b5 (Nordic TX) (all) (pres) (RX) 2026-12-06T07:24:39 1025.81 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b150db7000002e8 (Nordic TX) (all) (temp) (RX) 2026-12-06T07:24:39 7.44°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b150ee300001efc (Nordic TX) (all) (humi) (RX) 2026-12-06T07:29:39 79.32%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b150ee3000190b7 (Nordic TX) (all) (pres) (RX) 2026-12-06T07:29:39 1025.83 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b150ee3000002e5 (Nordic TX) (all) (temp) (RX) 2026-12-06T07:29:39 7.41°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15101000001efe (Nordic TX) (all) (humi) (RX) 2026-12-06T07:34:40 79.34%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b151010000190b1 (Nordic TX) (all) (pres) (RX) 2026-12-06T07:34:40 1025.77 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b151010000002e3 (Nordic TX) (all) (temp) (RX) 2026-12-06T07:34:40 7.39°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15113d00001f03 (Nordic TX) (all) (humi) (RX) 2026-12-06T07:39:41 79.39%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15113d000190a8 (Nordic TX) (all) (pres) (RX) 2026-12-06T07:39:41 1025.68 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15113d000002dd (Nordic TX) (all) (temp) (RX) 2026-12-06T07:39:41 7.33°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15126a00001f01 (Nordic TX) (all) (humi) (RX) 2026-12-06T07:44:42 79.37%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15126a0001909f (Nordic TX) (all) (pres) (RX) 2026-12-06T07:44:42 1025.59 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15126a000002da (Nordic TX) (all) (temp) (RX) 2026-12-06T07:44:42 7.30°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15139600001f0d (Nordic TX) (all) (humi) (RX) 2026-12-06T07:49:42 79.49%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b151396000190a2 (Nordic TX) (all) (pres) (RX) 2026-12-06T07:49:42 1025.62 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b151396000002d9 (Nordic TX) (all) (temp) (RX) 2026-12-06T07:49:42 7.29°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1514c300001f0f (Nordic TX) (all) (humi) (RX) 2026-12-06T07:54:43 79.51%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1514c3000190a0 (Nordic TX) (all) (pres) (RX) 2026-12-06T07:54:43 1025.60 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1514c3000002d6 (Nordic TX) (all) (temp) (RX) 2026-12-06T07:54:43 7.26°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1515f000001f17 (Nordic TX) (all) (humi) (RX) 2026-12-06T07:59:44 79.59%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1515f0000190a0 (Nordic TX) (all) (pres) (RX) 2026-12-06T07:59:44 1025.60 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1515f0000002d5 (Nordic TX) (all) (temp) (RX) 2026-12-06T07:59:44 7.25°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15171c00001f1f (Nordic TX) (all) (humi) (RX) 2026-12-06T08:04:44 79.67%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15171c0001909e (Nordic TX) (all) (pres) (RX) 2026-12-06T08:04:44 1025.58 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15171c000002d1 (Nordic TX) (all) (temp) (RX) 2026-12-06T08:04:44 7.21°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15184900001f22 (Nordic TX) (all) (humi) (RX) 2026-12-06T08:09:45 79.70%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1518490001909f (Nordic TX) (all) (pres) (RX) 2026-12-06T08:09:45 1025.59 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b151849000002d0 (Nordic TX) (all) (temp) (RX) 2026-12-06T08:09:45 7.20°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15197600001f34 (Nordic TX) (all) (humi) (RX) 2026-12-06T08:14:46 79.88%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1519760001909e (Nordic TX) (all) (pres) (RX) 2026-12-06T08:14:46 1025.58 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b151976000002ce (Nordic TX) (all) (temp) (RX) 2026-12-06T08:14:46 7.18°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b151aa200001f2d (Nordic TX) (all) (humi) (RX) 2026-12-06T08:19:46 79.81%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b151aa20001909b (Nordic TX) (all) (pres) (RX) 2026-12-06T08:19:46 1025.55 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b151aa2000002cb (Nordic TX) (all) (temp) (RX) 2026-12-06T08:19:46 7.15°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b151bcf00001f2b (Nordic TX) (all) (humi) (RX) 2026-12-06T08:24:47 79.79%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b151bcf00019095 (Nordic TX) (all) (pres) (RX) 2026-12-06T08:24:47 1025.49 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b151bcf000002c8 (Nordic TX) (all) (temp) (RX) 2026-12-06T08:24:47 7.12°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b151cfc00001f37 (Nordic TX) (all) (humi) (RX) 2026-12-06T08:29:48 79.91%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b151cfc00019090 (Nordic TX) (all) (pres) (RX) 2026-12-06T08:29:48 1025.44 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b151cfc000002c1 (Nordic TX) (all) (temp) (RX) 2026-12-06T08:29:48 7.05°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b151e2800001f3a (Nordic TX) (all) (humi) (RX) 2026-12-06T08:34:48 79.94%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b151e2800019087 (Nordic TX) (all) (pres) (RX) 2026-12-06T08:34:48 1025.35 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b151e28000002bf (Nordic TX) (all) (temp) (RX) 2026-12-06T08:34:48 7.03°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b151f5500001f2f (Nordic TX) (all) (humi) (RX) 2026-12-06T08:39:49 79.83%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b151f5500019088 (Nordic TX) (all) (pres) (RX) 2026-12-06T08:39:49 1025.36 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b151f55000002be (Nordic TX) (all) (temp) (RX) 2026-12-06T08:39:49 7.02°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15208200001f28 (Nordic TX) (all) (humi) (RX) 2026-12-06T08:44:50 79.76%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1520820001908b (Nordic TX) (all) (pres) (RX) 2026-12-06T08:44:50 1025.39 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b152082000002b8 (Nordic TX) (all) (temp) (RX) 2026-12-06T08:44:50 6.96°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1521af00001f1d (Nordic TX) (all) (humi) (RX) 2026-12-06T08:49:51 79.65%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1521af00019091 (Nordic TX) (all) (pres) (RX) 2026-12-06T08:49:51 1025.45 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1521af000002ae (Nordic TX) (all) (temp) (RX) 2026-12-06T08:49:51 6.86°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1522db00001f12 (Nordic TX) (all) (humi) (RX) 2026-12-06T08:54:51 79.54%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1522db0001908f (Nordic TX) (all) (pres) (RX) 2026-12-06T08:54:51 1025.43 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1522db000002a3 (Nordic TX) (all) (temp) (RX) 2026-12-06T08:54:51 6.75°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15240800001f1c (Nordic TX) (all) (humi) (RX) 2026-12-06T08:59:52 79.64%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15240800019094 (Nordic TX) (all) (pres) (RX) 2026-12-06T08:59:52 1025.48 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15240800000299 (Nordic TX) (all) (temp) (RX) 2026-12-06T08:59:52 6.65°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15253500001f16 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:04:53 79.58%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15253500019090 (Nordic TX) (all) (pres) (RX) 2026-12-06T09:04:53 1025.44 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1525350000028e (Nordic TX) (all) (temp) (RX) 2026-12-06T09:04:53 6.54°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15266100001f11 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:09:53 79.53%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15266100019095 (Nordic TX) (all) (pres) (RX) 2026-12-06T09:09:53 1025.49 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15266100000284 (Nordic TX) (all) (temp) (RX) 2026-12-06T09:09:53 6.44°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15278e00001f18 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:14:54 79.60%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15278e00019094 (Nordic TX) (all) (pres) (RX) 2026-12-06T09:14:54 1025.48 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15278e00000278 (Nordic TX) (all) (temp) (RX) 2026-12-06T09:14:54 6.32°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1528bb00001f27 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:19:55 79.75%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1528bb00019089 (Nordic TX) (all) (pres) (RX) 2026-12-06T09:19:55 1025.37 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1528bb0000026e (Nordic TX) (all) (temp) (RX) 2026-12-06T09:19:55 6.22°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1529e700001f26 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:24:55 79.74%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1529e70001908d (Nordic TX) (all) (pres) (RX) 2026-12-06T09:24:55 1025.41 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1529e700000267 (Nordic TX) (all) (temp) (RX) 2026-12-06T09:24:55 6.15°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b152b1400001f26 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:29:56 79.74%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b152b1400019099 (Nordic TX) (all) (pres) (RX) 2026-12-06T09:29:56 1025.53 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b152b140000025e (Nordic TX) (all) (temp) (RX) 2026-12-06T09:29:56 6.06°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b152c4100001f29 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:34:57 79.77%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b152c4100019093 (Nordic TX) (all) (pres) (RX) 2026-12-06T09:34:57 1025.47 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b152c4100000255 (Nordic TX) (all) (temp) (RX) 2026-12-06T09:34:57 5.97°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b152d6d00001f39 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:39:57 79.93%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b152d6d00019090 (Nordic TX) (all) (pres) (RX) 2026-12-06T09:39:57 1025.44 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b152d6d0000024e (Nordic TX) (all) (temp) (RX) 2026-12-06T09:39:57 5.90°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b152e9a00001f47 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:44:58 80.07%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b152e9a0001908b (Nordic TX) (all) (pres) (RX) 2026-12-06T09:44:58 1025.39 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b152e9a00000248 (Nordic TX) (all) (temp) (RX) 2026-12-06T09:44:58 5.84°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b152fc700001f4e (Nordic TX) (all) (humi) (RX) 2026-12-06T09:49:59 80.14%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b152fc70001908b (Nordic TX) (all) (pres) (RX) 2026-12-06T09:49:59 1025.39 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b152fc700000243 (Nordic TX) (all) (temp) (RX) 2026-12-06T09:49:59 5.79°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1530f400001f61 (Nordic TX) (all) (humi) (RX) 2026-12-06T09:55:00 80.33%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1530f400019084 (Nordic TX) (all) (pres) (RX) 2026-12-06T09:55:00 1025.32 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1530f40000023d (Nordic TX) (all) (temp) (RX) 2026-12-06T09:55:00 5.73°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15322000001f68 (Nordic TX) (all) (humi) (RX) 2026-12-06T10:00:00 80.40%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15322000019081 (Nordic TX) (all) (pres) (RX) 2026-12-06T10:00:00 1025.29 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1532200000023a (Nordic TX) (all) (temp) (RX) 2026-12-06T10:00:00 5.70°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15334d00001f56 (Nordic TX) (all) (humi) (RX) 2026-12-06T10:05:01 80.22%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15334d00019078 (Nordic TX) (all) (pres) (RX) 2026-12-06T10:05:01 1025.20 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15334d00000235 (Nordic TX) (all) (temp) (RX) 2026-12-06T10:05:01 5.65°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15347a00001f72 (Nordic TX) (all) (humi) (RX) 2026-12-06T10:10:02 80.50%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15347a0001907f (Nordic TX) (all) (pres) (RX) 2026-12-06T10:10:02 1025.27 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15347a0000022e (Nordic TX) (all) (temp) (RX) 2026-12-06T10:10:02 5.58°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1535a600001f82 (Nordic TX) (all) (humi) (RX) 2026-12-06T10:15:02 80.66%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1535a600019085 (Nordic TX) (all) (pres) (RX) 2026-12-06T10:15:02 1025.33 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1535a60000022f (Nordic TX) (all) (temp) (RX) 2026-12-06T10:15:02 5.59°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1536d300001f7e (Nordic TX) (all) (humi) (RX) 2026-12-06T10:20:03 80.62%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1536d300019079 (Nordic TX) (all) (pres) (RX) 2026-12-06T10:20:03 1025.21 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1536d300000229 (Nordic TX) (all) (temp) (RX) 2026-12-06T10:20:03 5.53°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15380000001f7c (Nordic TX) (all) (humi) (RX) 2026-12-06T10:25:04 80.60%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1538000001907e (Nordic TX) (all) (pres) (RX) 2026-12-06T10:25:04 1025.26 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15380000000227 (Nordic TX) (all) (temp) (RX) 2026-12-06T10:25:04 5.51°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15392c00001f7e (Nordic TX) (all) (humi) (RX) 2026-12-06T10:30:04 80.62%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15392c00019086 (Nordic TX) (all) (pres) (RX) 2026-12-06T10:30:04 1025.34 hPa
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15392c00000220 (Nordic TX) (all) (temp) (RX) 2026-12-06T10:30:04 5.44°C
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b153a5900001f7b (Nordic TX) (all) (humi) (RX) 2026-12-06T10:35:05 80.59%
[2026-12-07T15:26:33] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b153a5900019091 (Nordic TX) (all) (pres) (RX) 2026-12-06T10:35:05 1025.45 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b153a590000021a (Nordic TX) (all) (temp) (RX) 2026-12-06T10:35:05 5.38°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b153b8600001f7f (Nordic TX) (all) (humi) (RX) 2026-12-06T10:40:06 80.63%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b153b860001908c (Nordic TX) (all) (pres) (RX) 2026-12-06T10:40:06 1025.40 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b153b8600000214 (Nordic TX) (all) (temp) (RX) 2026-12-06T10:40:06 5.32°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b153cb200001f8e (Nordic TX) (all) (humi) (RX) 2026-12-06T10:45:06 80.78%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b153cb20001907b (Nordic TX) (all) (pres) (RX) 2026-12-06T10:45:06 1025.23 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b153cb20000020b (Nordic TX) (all) (temp) (RX) 2026-12-06T10:45:06 5.23°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b153ddf00001f8b (Nordic TX) (all) (humi) (RX) 2026-12-06T10:50:07 80.75%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b153ddf00019087 (Nordic TX) (all) (pres) (RX) 2026-12-06T10:50:07 1025.35 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b153ddf00000207 (Nordic TX) (all) (temp) (RX) 2026-12-06T10:50:07 5.19°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b153f0c00001f94 (Nordic TX) (all) (humi) (RX) 2026-12-06T10:55:08 80.84%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b153f0c0001908a (Nordic TX) (all) (pres) (RX) 2026-12-06T10:55:08 1025.38 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b153f0c00000204 (Nordic TX) (all) (temp) (RX) 2026-12-06T10:55:08 5.16°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15403900001f93 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:00:09 80.83%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15403900019088 (Nordic TX) (all) (pres) (RX) 2026-12-06T11:00:09 1025.36 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15403900000200 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:00:09 5.12°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15416500001fa8 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:05:09 81.04%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15416500019084 (Nordic TX) (all) (pres) (RX) 2026-12-06T11:05:09 1025.32 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154165000001fc (Nordic TX) (all) (temp) (RX) 2026-12-06T11:05:09 5.08°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15429200001fb5 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:10:10 81.17%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15429200019087 (Nordic TX) (all) (pres) (RX) 2026-12-06T11:10:10 1025.35 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154292000001f9 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:10:10 5.05°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1543bf00001fac (Nordic TX) (all) (humi) (RX) 2026-12-06T11:15:11 81.08%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1543bf00019082 (Nordic TX) (all) (pres) (RX) 2026-12-06T11:15:11 1025.30 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1543bf000001f6 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:15:11 5.02°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1544eb00001fb9 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:20:11 81.21%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1544eb00019083 (Nordic TX) (all) (pres) (RX) 2026-12-06T11:20:11 1025.31 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1544eb000001f2 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:20:11 4.98°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15461800001fc5 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:25:12 81.33%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15461800019083 (Nordic TX) (all) (pres) (RX) 2026-12-06T11:25:12 1025.31 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154618000001f2 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:25:12 4.98°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15474500001fe8 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:30:13 81.68%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15474500019077 (Nordic TX) (all) (pres) (RX) 2026-12-06T11:30:13 1025.19 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154745000001f8 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:30:13 5.04°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15487100001fd1 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:35:13 81.45%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1548710001906e (Nordic TX) (all) (pres) (RX) 2026-12-06T11:35:13 1025.10 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154871000001f8 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:35:13 5.04°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15499e00001fd1 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:40:14 81.45%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15499e0001906e (Nordic TX) (all) (pres) (RX) 2026-12-06T11:40:14 1025.10 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15499e000001f6 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:40:14 5.02°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b154acb00001fdd (Nordic TX) (all) (humi) (RX) 2026-12-06T11:45:15 81.57%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b154acb00019069 (Nordic TX) (all) (pres) (RX) 2026-12-06T11:45:15 1025.05 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154acb000001f9 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:45:15 5.05°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b154bf700001fe4 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:50:15 81.64%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b154bf700019062 (Nordic TX) (all) (pres) (RX) 2026-12-06T11:50:15 1024.98 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154bf7000001f9 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:50:15 5.05°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b154d2400001fe7 (Nordic TX) (all) (humi) (RX) 2026-12-06T11:55:16 81.67%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b154d240001905c (Nordic TX) (all) (pres) (RX) 2026-12-06T11:55:16 1024.92 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154d24000001f9 (Nordic TX) (all) (temp) (RX) 2026-12-06T11:55:16 5.05°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b154e5100001fe7 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:00:17 81.67%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b154e510001905b (Nordic TX) (all) (pres) (RX) 2026-12-06T12:00:17 1024.91 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154e51000001f6 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:00:17 5.02°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b154f7d00001fe8 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:05:17 81.68%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b154f7d00019055 (Nordic TX) (all) (pres) (RX) 2026-12-06T12:05:17 1024.85 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b154f7d000001f4 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:05:17 5.00°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1550aa00001fe7 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:10:18 81.67%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1550aa0001905a (Nordic TX) (all) (pres) (RX) 2026-12-06T12:10:18 1024.90 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1550aa000001f2 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:10:18 4.98°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1551d700001fe3 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:15:19 81.63%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1551d70001905b (Nordic TX) (all) (pres) (RX) 2026-12-06T12:15:19 1024.91 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1551d7000001ef (Nordic TX) (all) (temp) (RX) 2026-12-06T12:15:19 4.95°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15530400001fd5 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:20:20 81.49%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15530400019054 (Nordic TX) (all) (pres) (RX) 2026-12-06T12:20:20 1024.84 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b155304000001e7 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:20:20 4.87°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1554300000200d (Nordic TX) (all) (humi) (RX) 2026-12-06T12:25:20 82.05%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15543000019054 (Nordic TX) (all) (pres) (RX) 2026-12-06T12:25:20 1024.84 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b155430000001e2 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:25:20 4.82°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15555d00002035 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:30:21 82.45%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15555d00019057 (Nordic TX) (all) (pres) (RX) 2026-12-06T12:30:21 1024.87 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15555d000001e3 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:30:21 4.83°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15568a00002029 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:35:22 82.33%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15568a00019058 (Nordic TX) (all) (pres) (RX) 2026-12-06T12:35:22 1024.88 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15568a000001e1 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:35:22 4.81°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1557b600002035 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:40:22 82.45%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1557b600019057 (Nordic TX) (all) (pres) (RX) 2026-12-06T12:40:22 1024.87 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1557b6000001e2 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:40:22 4.82°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1558e300002032 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:45:23 82.42%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1558e300019061 (Nordic TX) (all) (pres) (RX) 2026-12-06T12:45:23 1024.97 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1558e3000001e1 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:45:23 4.81°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b155a1000002043 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:50:24 82.59%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b155a1000019065 (Nordic TX) (all) (pres) (RX) 2026-12-06T12:50:24 1025.01 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b155a10000001e0 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:50:24 4.80°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b155b3c00002039 (Nordic TX) (all) (humi) (RX) 2026-12-06T12:55:24 82.49%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b155b3c00019062 (Nordic TX) (all) (pres) (RX) 2026-12-06T12:55:24 1024.98 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b155b3c000001e4 (Nordic TX) (all) (temp) (RX) 2026-12-06T12:55:24 4.84°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b155c690000202d (Nordic TX) (all) (humi) (RX) 2026-12-06T13:00:25 82.37%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b155c6900019062 (Nordic TX) (all) (pres) (RX) 2026-12-06T13:00:25 1024.98 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b155c69000001e0 (Nordic TX) (all) (temp) (RX) 2026-12-06T13:00:25 4.80°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b155d9600002053 (Nordic TX) (all) (humi) (RX) 2026-12-06T13:05:26 82.75%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b155d960001905a (Nordic TX) (all) (pres) (RX) 2026-12-06T13:05:26 1024.90 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b155d96000001e2 (Nordic TX) (all) (temp) (RX) 2026-12-06T13:05:26 4.82°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b155ec2000020a8 (Nordic TX) (all) (humi) (RX) 2026-12-06T13:10:26 83.60%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b155ec200019067 (Nordic TX) (all) (pres) (RX) 2026-12-06T13:10:26 1025.03 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b155ec2000001ee (Nordic TX) (all) (temp) (RX) 2026-12-06T13:10:26 4.94°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b155fef000020bf (Nordic TX) (all) (humi) (RX) 2026-12-06T13:15:27 83.83%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b155fef0001906a (Nordic TX) (all) (pres) (RX) 2026-12-06T13:15:27 1025.06 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b155fef00000203 (Nordic TX) (all) (temp) (RX) 2026-12-06T13:15:27 5.15°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15611c000020cb (Nordic TX) (all) (humi) (RX) 2026-12-06T13:20:28 83.95%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15611c00019073 (Nordic TX) (all) (pres) (RX) 2026-12-06T13:20:28 1025.15 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15611c00000217 (Nordic TX) (all) (temp) (RX) 2026-12-06T13:20:28 5.35°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b156249000020d6 (Nordic TX) (all) (humi) (RX) 2026-12-06T13:25:29 84.06%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1562490001906e (Nordic TX) (all) (pres) (RX) 2026-12-06T13:25:29 1025.10 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1562490000022f (Nordic TX) (all) (temp) (RX) 2026-12-06T13:25:29 5.59°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b156375000020c7 (Nordic TX) (all) (humi) (RX) 2026-12-06T13:30:29 83.91%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15637500019069 (Nordic TX) (all) (pres) (RX) 2026-12-06T13:30:29 1025.05 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15637500000248 (Nordic TX) (all) (temp) (RX) 2026-12-06T13:30:29 5.84°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1564a2000020ab (Nordic TX) (all) (humi) (RX) 2026-12-06T13:35:30 83.63%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1564a20001906a (Nordic TX) (all) (pres) (RX) 2026-12-06T13:35:30 1025.06 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1564a20000025b (Nordic TX) (all) (temp) (RX) 2026-12-06T13:35:30 6.03°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1565cf0000208a (Nordic TX) (all) (humi) (RX) 2026-12-06T13:40:31 83.30%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1565cf0001906b (Nordic TX) (all) (pres) (RX) 2026-12-06T13:40:31 1025.07 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1565cf00000268 (Nordic TX) (all) (temp) (RX) 2026-12-06T13:40:31 6.16°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1566fb0000207d (Nordic TX) (all) (humi) (RX) 2026-12-06T13:45:31 83.17%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1566fb0001906a (Nordic TX) (all) (pres) (RX) 2026-12-06T13:45:31 1025.06 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1566fb0000026c (Nordic TX) (all) (temp) (RX) 2026-12-06T13:45:31 6.20°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1568280000205f (Nordic TX) (all) (humi) (RX) 2026-12-06T13:50:32 82.87%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15682800019066 (Nordic TX) (all) (pres) (RX) 2026-12-06T13:50:32 1025.02 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1568280000026c (Nordic TX) (all) (temp) (RX) 2026-12-06T13:50:32 6.20°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15695500002073 (Nordic TX) (all) (humi) (RX) 2026-12-06T13:55:33 83.07%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1569550001905e (Nordic TX) (all) (pres) (RX) 2026-12-06T13:55:33 1024.94 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1569550000026c (Nordic TX) (all) (temp) (RX) 2026-12-06T13:55:33 6.20°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b156a810000205c (Nordic TX) (all) (humi) (RX) 2026-12-06T14:00:33 82.84%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b156a810001905b (Nordic TX) (all) (pres) (RX) 2026-12-06T14:00:33 1024.91 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b156a810000026d (Nordic TX) (all) (temp) (RX) 2026-12-06T14:00:33 6.21°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b156bae0000204d (Nordic TX) (all) (humi) (RX) 2026-12-06T14:05:34 82.69%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b156bae00019060 (Nordic TX) (all) (pres) (RX) 2026-12-06T14:05:34 1024.96 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b156bae00000266 (Nordic TX) (all) (temp) (RX) 2026-12-06T14:05:34 6.14°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b156cdb0000202b (Nordic TX) (all) (humi) (RX) 2026-12-06T14:10:35 82.35%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b156cdb00019068 (Nordic TX) (all) (pres) (RX) 2026-12-06T14:10:35 1025.04 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b156cdb0000025d (Nordic TX) (all) (temp) (RX) 2026-12-06T14:10:35 6.05°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b156e070000202d (Nordic TX) (all) (humi) (RX) 2026-12-06T14:15:35 82.37%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b156e070001907a (Nordic TX) (all) (pres) (RX) 2026-12-06T14:15:35 1025.22 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b156e0700000250 (Nordic TX) (all) (temp) (RX) 2026-12-06T14:15:35 5.92°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b156f3400002053 (Nordic TX) (all) (humi) (RX) 2026-12-06T14:20:36 82.75%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b156f3400019084 (Nordic TX) (all) (pres) (RX) 2026-12-06T14:20:36 1025.32 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b156f340000024f (Nordic TX) (all) (temp) (RX) 2026-12-06T14:20:36 5.91°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1570610000207b (Nordic TX) (all) (humi) (RX) 2026-12-06T14:25:37 83.15%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1570610001908d (Nordic TX) (all) (pres) (RX) 2026-12-06T14:25:37 1025.41 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15706100000256 (Nordic TX) (all) (temp) (RX) 2026-12-06T14:25:37 5.98°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15718e00002094 (Nordic TX) (all) (humi) (RX) 2026-12-06T14:30:38 83.40%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15718e0001908f (Nordic TX) (all) (pres) (RX) 2026-12-06T14:30:38 1025.43 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15718e00000265 (Nordic TX) (all) (temp) (RX) 2026-12-06T14:30:38 6.13°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1572ba00002088 (Nordic TX) (all) (humi) (RX) 2026-12-06T14:35:38 83.28%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1572ba00019093 (Nordic TX) (all) (pres) (RX) 2026-12-06T14:35:38 1025.47 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1572ba00000270 (Nordic TX) (all) (temp) (RX) 2026-12-06T14:35:38 6.24°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1573e70000208d (Nordic TX) (all) (humi) (RX) 2026-12-06T14:40:39 83.33%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1573e70001908a (Nordic TX) (all) (pres) (RX) 2026-12-06T14:40:39 1025.38 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1573e70000027a (Nordic TX) (all) (temp) (RX) 2026-12-06T14:40:39 6.34°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15751400002083 (Nordic TX) (all) (humi) (RX) 2026-12-06T14:45:40 83.23%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15751400019098 (Nordic TX) (all) (pres) (RX) 2026-12-06T14:45:40 1025.52 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15751400000286 (Nordic TX) (all) (temp) (RX) 2026-12-06T14:45:40 6.46°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15764000002072 (Nordic TX) (all) (humi) (RX) 2026-12-06T14:50:40 83.06%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15764000019096 (Nordic TX) (all) (pres) (RX) 2026-12-06T14:50:40 1025.50 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1576400000028c (Nordic TX) (all) (temp) (RX) 2026-12-06T14:50:40 6.52°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15776d00002074 (Nordic TX) (all) (humi) (RX) 2026-12-06T14:55:41 83.08%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15776d000190a0 (Nordic TX) (all) (pres) (RX) 2026-12-06T14:55:41 1025.60 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15776d0000028f (Nordic TX) (all) (temp) (RX) 2026-12-06T14:55:41 6.55°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15789a0000206d (Nordic TX) (all) (humi) (RX) 2026-12-06T15:00:42 83.01%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15789a00019097 (Nordic TX) (all) (pres) (RX) 2026-12-06T15:00:42 1025.51 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15789a00000295 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:00:42 6.61°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1579c600002068 (Nordic TX) (all) (humi) (RX) 2026-12-06T15:05:42 82.96%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1579c60001908d (Nordic TX) (all) (pres) (RX) 2026-12-06T15:05:42 1025.41 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1579c60000029a (Nordic TX) (all) (temp) (RX) 2026-12-06T15:05:42 6.66°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b157af30000206e (Nordic TX) (all) (humi) (RX) 2026-12-06T15:10:43 83.02%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b157af300019097 (Nordic TX) (all) (pres) (RX) 2026-12-06T15:10:43 1025.51 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b157af30000029a (Nordic TX) (all) (temp) (RX) 2026-12-06T15:10:43 6.66°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b157c200000207e (Nordic TX) (all) (humi) (RX) 2026-12-06T15:15:44 83.18%
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b157c200001909e (Nordic TX) (all) (pres) (RX) 2026-12-06T15:15:44 1025.58 hPa
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b157c20000002a3 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:15:44 6.75°C
[2026-12-07T15:26:34] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b157d4c00002088 (Nordic TX) (all) (humi) (RX) 2026-12-06T15:20:44 83.28%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b157d4c000190a2 (Nordic TX) (all) (pres) (RX) 2026-12-06T15:20:44 1025.62 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b157d4c000002a9 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:20:44 6.81°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b157e7900002086 (Nordic TX) (all) (humi) (RX) 2026-12-06T15:25:45 83.26%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b157e79000190aa (Nordic TX) (all) (pres) (RX) 2026-12-06T15:25:45 1025.70 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b157e79000002b2 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:25:45 6.90°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b157fa600002085 (Nordic TX) (all) (humi) (RX) 2026-12-06T15:30:46 83.25%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b157fa6000190c1 (Nordic TX) (all) (pres) (RX) 2026-12-06T15:30:46 1025.93 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b157fa6000002b9 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:30:46 6.97°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1580d300002073 (Nordic TX) (all) (humi) (RX) 2026-12-06T15:35:47 83.07%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1580d3000190bc (Nordic TX) (all) (pres) (RX) 2026-12-06T15:35:47 1025.88 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1580d3000002c1 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:35:47 7.05°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1581ff00002068 (Nordic TX) (all) (humi) (RX) 2026-12-06T15:40:47 82.96%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1581ff000190ba (Nordic TX) (all) (pres) (RX) 2026-12-06T15:40:47 1025.86 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1581ff000002c4 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:40:47 7.08°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15832c0000206e (Nordic TX) (all) (humi) (RX) 2026-12-06T15:45:48 83.02%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15832c000190be (Nordic TX) (all) (pres) (RX) 2026-12-06T15:45:48 1025.90 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15832c000002c4 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:45:48 7.08°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15845900002062 (Nordic TX) (all) (humi) (RX) 2026-12-06T15:50:49 82.90%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b158459000190bf (Nordic TX) (all) (pres) (RX) 2026-12-06T15:50:49 1025.91 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b158459000002c5 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:50:49 7.09°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15858500002061 (Nordic TX) (all) (humi) (RX) 2026-12-06T15:55:49 82.89%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b158585000190ba (Nordic TX) (all) (pres) (RX) 2026-12-06T15:55:49 1025.86 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b158585000002c9 (Nordic TX) (all) (temp) (RX) 2026-12-06T15:55:49 7.13°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1586b200002066 (Nordic TX) (all) (humi) (RX) 2026-12-06T16:00:50 82.94%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1586b2000190bf (Nordic TX) (all) (pres) (RX) 2026-12-06T16:00:50 1025.91 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1586b2000002cf (Nordic TX) (all) (temp) (RX) 2026-12-06T16:00:50 7.19°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1587df0000205e (Nordic TX) (all) (humi) (RX) 2026-12-06T16:05:51 82.86%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1587df000190ba (Nordic TX) (all) (pres) (RX) 2026-12-06T16:05:51 1025.86 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1587df000002d3 (Nordic TX) (all) (temp) (RX) 2026-12-06T16:05:51 7.23°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15890b00002061 (Nordic TX) (all) (humi) (RX) 2026-12-06T16:10:51 82.89%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15890b000190be (Nordic TX) (all) (pres) (RX) 2026-12-06T16:10:51 1025.90 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15890b000002da (Nordic TX) (all) (temp) (RX) 2026-12-06T16:10:51 7.30°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b158a380000205f (Nordic TX) (all) (humi) (RX) 2026-12-06T16:15:52 82.87%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b158a38000190bd (Nordic TX) (all) (pres) (RX) 2026-12-06T16:15:52 1025.89 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b158a38000002e1 (Nordic TX) (all) (temp) (RX) 2026-12-06T16:15:52 7.37°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b158b6500002052 (Nordic TX) (all) (humi) (RX) 2026-12-06T16:20:53 82.74%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b158b65000190c4 (Nordic TX) (all) (pres) (RX) 2026-12-06T16:20:53 1025.96 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b158b65000002e8 (Nordic TX) (all) (temp) (RX) 2026-12-06T16:20:53 7.44°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b158c9100002059 (Nordic TX) (all) (humi) (RX) 2026-12-06T16:25:53 82.81%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b158c91000190bf (Nordic TX) (all) (pres) (RX) 2026-12-06T16:25:53 1025.91 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b158c91000002f0 (Nordic TX) (all) (temp) (RX) 2026-12-06T16:25:53 7.52°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b158dbe0000205a (Nordic TX) (all) (humi) (RX) 2026-12-06T16:30:54 82.82%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b158dbe000190c3 (Nordic TX) (all) (pres) (RX) 2026-12-06T16:30:54 1025.95 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b158dbe000002f6 (Nordic TX) (all) (temp) (RX) 2026-12-06T16:30:54 7.58°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b158eeb0000204a (Nordic TX) (all) (humi) (RX) 2026-12-06T16:35:55 82.66%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b158eeb000190c5 (Nordic TX) (all) (pres) (RX) 2026-12-06T16:35:55 1025.97 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b158eeb000002ff (Nordic TX) (all) (temp) (RX) 2026-12-06T16:35:55 7.67°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15901700002036 (Nordic TX) (all) (humi) (RX) 2026-12-06T16:40:55 82.46%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159017000190c4 (Nordic TX) (all) (pres) (RX) 2026-12-06T16:40:55 1025.96 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15901700000307 (Nordic TX) (all) (temp) (RX) 2026-12-06T16:40:55 7.75°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15914400002027 (Nordic TX) (all) (humi) (RX) 2026-12-06T16:45:56 82.31%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159144000190c6 (Nordic TX) (all) (pres) (RX) 2026-12-06T16:45:56 1025.98 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1591440000030c (Nordic TX) (all) (temp) (RX) 2026-12-06T16:45:56 7.80°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1592710000201e (Nordic TX) (all) (humi) (RX) 2026-12-06T16:50:57 82.22%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159271000190ca (Nordic TX) (all) (pres) (RX) 2026-12-06T16:50:57 1026.02 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1592710000030e (Nordic TX) (all) (temp) (RX) 2026-12-06T16:50:57 7.82°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15939e00001fff (Nordic TX) (all) (humi) (RX) 2026-12-06T16:55:58 81.91%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15939e000190d6 (Nordic TX) (all) (pres) (RX) 2026-12-06T16:55:58 1026.14 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15939e00000314 (Nordic TX) (all) (temp) (RX) 2026-12-06T16:55:58 7.88°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1594ca00001ff5 (Nordic TX) (all) (humi) (RX) 2026-12-06T17:00:58 81.81%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1594ca000190d0 (Nordic TX) (all) (pres) (RX) 2026-12-06T17:00:58 1026.08 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1594ca00000317 (Nordic TX) (all) (temp) (RX) 2026-12-06T17:00:58 7.91°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1595f700001fe7 (Nordic TX) (all) (humi) (RX) 2026-12-06T17:05:59 81.67%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1595f7000190d7 (Nordic TX) (all) (pres) (RX) 2026-12-06T17:05:59 1026.15 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1595f700000313 (Nordic TX) (all) (temp) (RX) 2026-12-06T17:05:59 7.87°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15972400002003 (Nordic TX) (all) (humi) (RX) 2026-12-06T17:11:00 81.95%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159724000190df (Nordic TX) (all) (pres) (RX) 2026-12-06T17:11:00 1026.23 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1597240000031a (Nordic TX) (all) (temp) (RX) 2026-12-06T17:11:00 7.94°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15985000001fe7 (Nordic TX) (all) (humi) (RX) 2026-12-06T17:16:00 81.67%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159850000190e7 (Nordic TX) (all) (pres) (RX) 2026-12-06T17:16:00 1026.31 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15985000000326 (Nordic TX) (all) (temp) (RX) 2026-12-06T17:16:00 8.06°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15997d00001fd9 (Nordic TX) (all) (humi) (RX) 2026-12-06T17:21:01 81.53%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15997d000190f2 (Nordic TX) (all) (pres) (RX) 2026-12-06T17:21:01 1026.42 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15997d0000032f (Nordic TX) (all) (temp) (RX) 2026-12-06T17:21:01 8.15°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b159aaa00001fbd (Nordic TX) (all) (humi) (RX) 2026-12-06T17:26:02 81.25%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159aaa000190f1 (Nordic TX) (all) (pres) (RX) 2026-12-06T17:26:02 1026.41 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b159aaa00000338 (Nordic TX) (all) (temp) (RX) 2026-12-06T17:26:02 8.24°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b159bd600001fbc (Nordic TX) (all) (humi) (RX) 2026-12-06T17:31:02 81.24%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159bd6000190fc (Nordic TX) (all) (pres) (RX) 2026-12-06T17:31:02 1026.52 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b159bd600000340 (Nordic TX) (all) (temp) (RX) 2026-12-06T17:31:02 8.32°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b159d0300001fab (Nordic TX) (all) (humi) (RX) 2026-12-06T17:36:03 81.07%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159d03000190fc (Nordic TX) (all) (pres) (RX) 2026-12-06T17:36:03 1026.52 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b159d0300000350 (Nordic TX) (all) (temp) (RX) 2026-12-06T17:36:03 8.48°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b159e3000001f99 (Nordic TX) (all) (humi) (RX) 2026-12-06T17:41:04 80.89%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159e3000019100 (Nordic TX) (all) (pres) (RX) 2026-12-06T17:41:04 1026.56 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b159e3000000360 (Nordic TX) (all) (temp) (RX) 2026-12-06T17:41:04 8.64°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b159f5c00001f72 (Nordic TX) (all) (humi) (RX) 2026-12-06T17:46:04 80.50%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b159f5c00019104 (Nordic TX) (all) (pres) (RX) 2026-12-06T17:46:04 1026.60 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b159f5c00000374 (Nordic TX) (all) (temp) (RX) 2026-12-06T17:46:04 8.84°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15a08900001f48 (Nordic TX) (all) (humi) (RX) 2026-12-06T17:51:05 80.08%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15a08900019109 (Nordic TX) (all) (pres) (RX) 2026-12-06T17:51:05 1026.65 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15a0890000038d (Nordic TX) (all) (temp) (RX) 2026-12-06T17:51:05 9.09°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15a1b600001f28 (Nordic TX) (all) (humi) (RX) 2026-12-06T17:56:06 79.76%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15a1b60001910e (Nordic TX) (all) (pres) (RX) 2026-12-06T17:56:06 1026.70 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15a1b6000003a1 (Nordic TX) (all) (temp) (RX) 2026-12-06T17:56:06 9.29°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15a2e300001ee3 (Nordic TX) (all) (humi) (RX) 2026-12-06T18:01:07 79.07%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15a2e300019111 (Nordic TX) (all) (pres) (RX) 2026-12-06T18:01:07 1026.73 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15a2e3000003b4 (Nordic TX) (all) (temp) (RX) 2026-12-06T18:01:07 9.48°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15a40f00001e82 (Nordic TX) (all) (humi) (RX) 2026-12-06T18:06:07 78.10%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15a40f0001911c (Nordic TX) (all) (pres) (RX) 2026-12-06T18:06:07 1026.84 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15a40f000003c8 (Nordic TX) (all) (temp) (RX) 2026-12-06T18:06:07 9.68°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15a53c00001e5d (Nordic TX) (all) (humi) (RX) 2026-12-06T18:11:08 77.73%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15a53c00019115 (Nordic TX) (all) (pres) (RX) 2026-12-06T18:11:08 1026.77 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15a53c000003e0 (Nordic TX) (all) (temp) (RX) 2026-12-06T18:11:08 9.92°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15a66900001e15 (Nordic TX) (all) (humi) (RX) 2026-12-06T18:16:09 77.01%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15a66900019119 (Nordic TX) (all) (pres) (RX) 2026-12-06T18:16:09 1026.81 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15a66900000401 (Nordic TX) (all) (temp) (RX) 2026-12-06T18:16:09 10.25°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15a79500001dbb (Nordic TX) (all) (humi) (RX) 2026-12-06T18:21:09 76.11%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15a7950001911a (Nordic TX) (all) (pres) (RX) 2026-12-06T18:21:09 1026.82 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15a79500000431 (Nordic TX) (all) (temp) (RX) 2026-12-06T18:21:09 10.73°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15a8c200001d79 (Nordic TX) (all) (humi) (RX) 2026-12-06T18:26:10 75.45%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15a8c200019112 (Nordic TX) (all) (pres) (RX) 2026-12-06T18:26:10 1026.74 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15a8c200000476 (Nordic TX) (all) (temp) (RX) 2026-12-06T18:26:10 11.42°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15a9ef00001cd9 (Nordic TX) (all) (humi) (RX) 2026-12-06T18:31:11 73.85%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15a9ef0001910b (Nordic TX) (all) (pres) (RX) 2026-12-06T18:31:11 1026.67 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15a9ef0000048d (Nordic TX) (all) (temp) (RX) 2026-12-06T18:31:11 11.65°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ab1b00001c8e (Nordic TX) (all) (humi) (RX) 2026-12-06T18:36:11 73.10%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ab1b0001910c (Nordic TX) (all) (pres) (RX) 2026-12-06T18:36:11 1026.68 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ab1b0000048e (Nordic TX) (all) (temp) (RX) 2026-12-06T18:36:11 11.66°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ac4800001c64 (Nordic TX) (all) (humi) (RX) 2026-12-06T18:41:12 72.68%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ac4800019107 (Nordic TX) (all) (pres) (RX) 2026-12-06T18:41:12 1026.63 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ac4800000492 (Nordic TX) (all) (temp) (RX) 2026-12-06T18:41:12 11.70°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ad7500001c40 (Nordic TX) (all) (humi) (RX) 2026-12-06T18:46:13 72.32%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ad7500019105 (Nordic TX) (all) (pres) (RX) 2026-12-06T18:46:13 1026.61 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ad75000004a2 (Nordic TX) (all) (temp) (RX) 2026-12-06T18:46:13 11.86°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15aea100001bfe (Nordic TX) (all) (humi) (RX) 2026-12-06T18:51:13 71.66%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15aea10001910f (Nordic TX) (all) (pres) (RX) 2026-12-06T18:51:13 1026.71 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15aea1000004be (Nordic TX) (all) (temp) (RX) 2026-12-06T18:51:13 12.14°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15afce00001bae (Nordic TX) (all) (humi) (RX) 2026-12-06T18:56:14 70.86%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15afce00019115 (Nordic TX) (all) (pres) (RX) 2026-12-06T18:56:14 1026.77 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15afce000004e8 (Nordic TX) (all) (temp) (RX) 2026-12-06T18:56:14 12.56°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15b0fb00001b3b (Nordic TX) (all) (humi) (RX) 2026-12-06T19:01:15 69.71%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15b0fb0001910c (Nordic TX) (all) (pres) (RX) 2026-12-06T19:01:15 1026.68 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15b0fb00000504 (Nordic TX) (all) (temp) (RX) 2026-12-06T19:01:15 12.84°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15b22800001af1 (Nordic TX) (all) (humi) (RX) 2026-12-06T19:06:16 68.97%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15b2280001910f (Nordic TX) (all) (pres) (RX) 2026-12-06T19:06:16 1026.71 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15b22800000524 (Nordic TX) (all) (temp) (RX) 2026-12-06T19:06:16 13.16°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15b35400001abc (Nordic TX) (all) (humi) (RX) 2026-12-06T19:11:16 68.44%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15b35400019100 (Nordic TX) (all) (pres) (RX) 2026-12-06T19:11:16 1026.56 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15b3540000056f (Nordic TX) (all) (temp) (RX) 2026-12-06T19:11:16 13.91°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15b481000019d9 (Nordic TX) (all) (humi) (RX) 2026-12-06T19:16:17 66.17%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15b481000190f5 (Nordic TX) (all) (pres) (RX) 2026-12-06T19:16:17 1026.45 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15b481000005a3 (Nordic TX) (all) (temp) (RX) 2026-12-06T19:16:17 14.43°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15b5ae00001996 (Nordic TX) (all) (humi) (RX) 2026-12-06T19:21:18 65.50%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15b5ae000190e7 (Nordic TX) (all) (pres) (RX) 2026-12-06T19:21:18 1026.31 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15b5ae0000058d (Nordic TX) (all) (temp) (RX) 2026-12-06T19:21:18 14.21°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15b6da000019a0 (Nordic TX) (all) (humi) (RX) 2026-12-06T19:26:18 65.60%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15b6da000190e1 (Nordic TX) (all) (pres) (RX) 2026-12-06T19:26:18 1026.25 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15b6da0000056c (Nordic TX) (all) (temp) (RX) 2026-12-06T19:26:18 13.88°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15b807000019a6 (Nordic TX) (all) (humi) (RX) 2026-12-06T19:31:19 65.66%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15b807000190e3 (Nordic TX) (all) (pres) (RX) 2026-12-06T19:31:19 1026.27 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15b8070000055d (Nordic TX) (all) (temp) (RX) 2026-12-06T19:31:19 13.73°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15b9340000199e (Nordic TX) (all) (humi) (RX) 2026-12-06T19:36:20 65.58%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15b934000190da (Nordic TX) (all) (pres) (RX) 2026-12-06T19:36:20 1026.18 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15b93400000551 (Nordic TX) (all) (temp) (RX) 2026-12-06T19:36:20 13.61°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ba6000001993 (Nordic TX) (all) (humi) (RX) 2026-12-06T19:41:20 65.47%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ba60000190ce (Nordic TX) (all) (pres) (RX) 2026-12-06T19:41:20 1026.06 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ba6000000540 (Nordic TX) (all) (temp) (RX) 2026-12-06T19:41:20 13.44°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15bb8d0000199f (Nordic TX) (all) (humi) (RX) 2026-12-06T19:46:21 65.59%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15bb8d000190d6 (Nordic TX) (all) (pres) (RX) 2026-12-06T19:46:21 1026.14 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15bb8d00000543 (Nordic TX) (all) (temp) (RX) 2026-12-06T19:46:21 13.47°C
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15bcba000019c0 (Nordic TX) (all) (humi) (RX) 2026-12-06T19:51:22 65.92%
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15bcba000190cb (Nordic TX) (all) (pres) (RX) 2026-12-06T19:51:22 1026.03 hPa
[2026-12-07T15:26:35] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15bcba00000555 (Nordic TX) (all) (temp) (RX) 2026-12-06T19:51:22 13.65°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15bde60000194e (Nordic TX) (all) (humi) (RX) 2026-12-06T19:56:22 64.78%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15bde6000190c3 (Nordic TX) (all) (pres) (RX) 2026-12-06T19:56:22 1025.95 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15bde600000570 (Nordic TX) (all) (temp) (RX) 2026-12-06T19:56:22 13.92°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15bf130000194c (Nordic TX) (all) (humi) (RX) 2026-12-06T20:01:23 64.76%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15bf13000190c4 (Nordic TX) (all) (pres) (RX) 2026-12-06T20:01:23 1025.96 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15bf130000056b (Nordic TX) (all) (temp) (RX) 2026-12-06T20:01:23 13.87°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15c04000001946 (Nordic TX) (all) (humi) (RX) 2026-12-06T20:06:24 64.70%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15c040000190bf (Nordic TX) (all) (pres) (RX) 2026-12-06T20:06:24 1025.91 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15c04000000566 (Nordic TX) (all) (temp) (RX) 2026-12-06T20:06:24 13.82°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15c16d0000192b (Nordic TX) (all) (humi) (RX) 2026-12-06T20:11:25 64.43%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15c16d000190b9 (Nordic TX) (all) (pres) (RX) 2026-12-06T20:11:25 1025.85 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15c16d0000057c (Nordic TX) (all) (temp) (RX) 2026-12-06T20:11:25 14.04°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15c299000018ce (Nordic TX) (all) (humi) (RX) 2026-12-06T20:16:25 63.50%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15c299000190be (Nordic TX) (all) (pres) (RX) 2026-12-06T20:16:25 1025.90 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15c299000005a5 (Nordic TX) (all) (temp) (RX) 2026-12-06T20:16:25 14.45°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15c3c600001875 (Nordic TX) (all) (humi) (RX) 2026-12-06T20:21:26 62.61%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15c3c6000190b0 (Nordic TX) (all) (pres) (RX) 2026-12-06T20:21:26 1025.76 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15c3c6000005e9 (Nordic TX) (all) (temp) (RX) 2026-12-06T20:21:26 15.13°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15c4f3000017c2 (Nordic TX) (all) (humi) (RX) 2026-12-06T20:26:27 60.82%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15c4f3000190ae (Nordic TX) (all) (pres) (RX) 2026-12-06T20:26:27 1025.74 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15c4f30000061e (Nordic TX) (all) (temp) (RX) 2026-12-06T20:26:27 15.66°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15c61f0000177a (Nordic TX) (all) (humi) (RX) 2026-12-06T20:31:27 60.10%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15c61f000190a4 (Nordic TX) (all) (pres) (RX) 2026-12-06T20:31:27 1025.64 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15c61f0000063d (Nordic TX) (all) (temp) (RX) 2026-12-06T20:31:27 15.97°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15c74c00001701 (Nordic TX) (all) (humi) (RX) 2026-12-06T20:36:28 58.89%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15c74c0001909c (Nordic TX) (all) (pres) (RX) 2026-12-06T20:36:28 1025.56 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15c74c00000681 (Nordic TX) (all) (temp) (RX) 2026-12-06T20:36:28 16.65°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15c879000016de (Nordic TX) (all) (humi) (RX) 2026-12-06T20:41:29 58.54%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15c87900019093 (Nordic TX) (all) (pres) (RX) 2026-12-06T20:41:29 1025.47 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15c87900000687 (Nordic TX) (all) (temp) (RX) 2026-12-06T20:41:29 16.71°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15c9a50000162e (Nordic TX) (all) (humi) (RX) 2026-12-06T20:46:29 56.78%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15c9a500019088 (Nordic TX) (all) (pres) (RX) 2026-12-06T20:46:29 1025.36 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15c9a5000006db (Nordic TX) (all) (temp) (RX) 2026-12-06T20:46:29 17.55°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15cad200001577 (Nordic TX) (all) (humi) (RX) 2026-12-06T20:51:30 54.95%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15cad200019093 (Nordic TX) (all) (pres) (RX) 2026-12-06T20:51:30 1025.47 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15cad20000073c (Nordic TX) (all) (temp) (RX) 2026-12-06T20:51:30 18.52°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15cbff000014ab (Nordic TX) (all) (humi) (RX) 2026-12-06T20:56:31 52.91%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15cbff0001909f (Nordic TX) (all) (pres) (RX) 2026-12-06T20:56:31 1025.59 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15cbff00000781 (Nordic TX) (all) (temp) (RX) 2026-12-06T20:56:31 19.21°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15cd2b00001444 (Nordic TX) (all) (humi) (RX) 2026-12-06T21:01:31 51.88%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15cd2b0001909f (Nordic TX) (all) (pres) (RX) 2026-12-06T21:01:31 1025.59 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15cd2b000007b5 (Nordic TX) (all) (temp) (RX) 2026-12-06T21:01:31 19.73°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ce58000013b8 (Nordic TX) (all) (humi) (RX) 2026-12-06T21:06:32 50.48%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ce58000190a3 (Nordic TX) (all) (pres) (RX) 2026-12-06T21:06:32 1025.63 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ce58000007d2 (Nordic TX) (all) (temp) (RX) 2026-12-06T21:06:32 20.02°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15cf850000134f (Nordic TX) (all) (humi) (RX) 2026-12-06T21:11:33 49.43%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15cf85000190a8 (Nordic TX) (all) (pres) (RX) 2026-12-06T21:11:33 1025.68 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15cf85000007ee (Nordic TX) (all) (temp) (RX) 2026-12-06T21:11:33 20.30°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15d0b100001321 (Nordic TX) (all) (humi) (RX) 2026-12-06T21:16:33 48.97%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15d0b1000190af (Nordic TX) (all) (pres) (RX) 2026-12-06T21:16:33 1025.75 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15d0b10000080d (Nordic TX) (all) (temp) (RX) 2026-12-06T21:16:33 20.61°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15d1de0000133c (Nordic TX) (all) (humi) (RX) 2026-12-06T21:21:34 49.24%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15d1de000190b1 (Nordic TX) (all) (pres) (RX) 2026-12-06T21:21:34 1025.77 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15d1de00000822 (Nordic TX) (all) (temp) (RX) 2026-12-06T21:21:34 20.82°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15d30b0000133d (Nordic TX) (all) (humi) (RX) 2026-12-06T21:26:35 49.25%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15d30b000190b2 (Nordic TX) (all) (pres) (RX) 2026-12-06T21:26:35 1025.78 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15d30b0000080f (Nordic TX) (all) (temp) (RX) 2026-12-06T21:26:35 20.63°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15d43800001352 (Nordic TX) (all) (humi) (RX) 2026-12-06T21:31:36 49.46%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15d438000190ad (Nordic TX) (all) (pres) (RX) 2026-12-06T21:31:36 1025.73 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15d438000007fd (Nordic TX) (all) (temp) (RX) 2026-12-06T21:31:36 20.45°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15d5640000134a (Nordic TX) (all) (humi) (RX) 2026-12-06T21:36:36 49.38%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15d564000190ab (Nordic TX) (all) (pres) (RX) 2026-12-06T21:36:36 1025.71 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15d564000007eb (Nordic TX) (all) (temp) (RX) 2026-12-06T21:36:36 20.27°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15d6910000133d (Nordic TX) (all) (humi) (RX) 2026-12-06T21:41:37 49.25%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15d691000190a7 (Nordic TX) (all) (pres) (RX) 2026-12-06T21:41:37 1025.67 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15d691000007e0 (Nordic TX) (all) (temp) (RX) 2026-12-06T21:41:37 20.16°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15d7be00001315 (Nordic TX) (all) (humi) (RX) 2026-12-06T21:46:38 48.85%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15d7be0001909e (Nordic TX) (all) (pres) (RX) 2026-12-06T21:46:38 1025.58 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15d7be000007cf (Nordic TX) (all) (temp) (RX) 2026-12-06T21:46:38 19.99°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15d8ea00001301 (Nordic TX) (all) (humi) (RX) 2026-12-06T21:51:38 48.65%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15d8ea00019097 (Nordic TX) (all) (pres) (RX) 2026-12-06T21:51:38 1025.51 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15d8ea000007ca (Nordic TX) (all) (temp) (RX) 2026-12-06T21:51:38 19.94°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15da17000012cc (Nordic TX) (all) (humi) (RX) 2026-12-06T21:56:39 48.12%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15da170001909f (Nordic TX) (all) (pres) (RX) 2026-12-06T21:56:39 1025.59 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15da17000007e4 (Nordic TX) (all) (temp) (RX) 2026-12-06T21:56:39 20.20°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15db44000012a9 (Nordic TX) (all) (humi) (RX) 2026-12-06T22:01:40 47.77%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15db440001909c (Nordic TX) (all) (pres) (RX) 2026-12-06T22:01:40 1025.56 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15db44000007eb (Nordic TX) (all) (temp) (RX) 2026-12-06T22:01:40 20.27°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15dc70000012ab (Nordic TX) (all) (humi) (RX) 2026-12-06T22:06:40 47.79%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15dc7000019096 (Nordic TX) (all) (pres) (RX) 2026-12-06T22:06:40 1025.50 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15dc70000007e0 (Nordic TX) (all) (temp) (RX) 2026-12-06T22:06:40 20.16°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15dd9d0000129b (Nordic TX) (all) (humi) (RX) 2026-12-06T22:11:41 47.63%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15dd9d00019086 (Nordic TX) (all) (pres) (RX) 2026-12-06T22:11:41 1025.34 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15dd9d000007cf (Nordic TX) (all) (temp) (RX) 2026-12-06T22:11:41 19.99°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15deca0000129b (Nordic TX) (all) (humi) (RX) 2026-12-06T22:16:42 47.63%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15deca00019079 (Nordic TX) (all) (pres) (RX) 2026-12-06T22:16:42 1025.21 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15deca000007df (Nordic TX) (all) (temp) (RX) 2026-12-06T22:16:42 20.15°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15dff600001250 (Nordic TX) (all) (humi) (RX) 2026-12-06T22:21:42 46.88%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15dff600019074 (Nordic TX) (all) (pres) (RX) 2026-12-06T22:21:42 1025.16 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15dff600000809 (Nordic TX) (all) (temp) (RX) 2026-12-06T22:21:42 20.57°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15e12300001218 (Nordic TX) (all) (humi) (RX) 2026-12-06T22:26:43 46.32%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15e12300019070 (Nordic TX) (all) (pres) (RX) 2026-12-06T22:26:43 1025.12 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15e12300000823 (Nordic TX) (all) (temp) (RX) 2026-12-06T22:26:43 20.83°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15e250000011f6 (Nordic TX) (all) (humi) (RX) 2026-12-06T22:31:44 45.98%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15e25000019076 (Nordic TX) (all) (pres) (RX) 2026-12-06T22:31:44 1025.18 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15e25000000834 (Nordic TX) (all) (temp) (RX) 2026-12-06T22:31:44 21.00°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15e37d000011d1 (Nordic TX) (all) (humi) (RX) 2026-12-06T22:36:45 45.61%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15e37d00019081 (Nordic TX) (all) (pres) (RX) 2026-12-06T22:36:45 1025.29 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15e37d00000855 (Nordic TX) (all) (temp) (RX) 2026-12-06T22:36:45 21.33°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15e4a900001194 (Nordic TX) (all) (humi) (RX) 2026-12-06T22:41:45 45.00%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15e4a90001907f (Nordic TX) (all) (pres) (RX) 2026-12-06T22:41:45 1025.27 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15e4a900000852 (Nordic TX) (all) (temp) (RX) 2026-12-06T22:41:45 21.30°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15e5d600001180 (Nordic TX) (all) (humi) (RX) 2026-12-06T22:46:46 44.80%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15e5d60001908a (Nordic TX) (all) (pres) (RX) 2026-12-06T22:46:46 1025.38 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15e5d600000872 (Nordic TX) (all) (temp) (RX) 2026-12-06T22:46:46 21.62°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15e70300001123 (Nordic TX) (all) (humi) (RX) 2026-12-06T22:51:47 43.87%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15e70300019088 (Nordic TX) (all) (pres) (RX) 2026-12-06T22:51:47 1025.36 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15e703000008c6 (Nordic TX) (all) (temp) (RX) 2026-12-06T22:51:47 22.46°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15e82f000010bc (Nordic TX) (all) (humi) (RX) 2026-12-06T22:56:47 42.84%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15e82f0001907d (Nordic TX) (all) (pres) (RX) 2026-12-06T22:56:47 1025.25 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15e82f00000903 (Nordic TX) (all) (temp) (RX) 2026-12-06T22:56:47 23.07°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15e95c00001092 (Nordic TX) (all) (humi) (RX) 2026-12-06T23:01:48 42.42%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15e95c00019071 (Nordic TX) (all) (pres) (RX) 2026-12-06T23:01:48 1025.13 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15e95c000008ff (Nordic TX) (all) (temp) (RX) 2026-12-06T23:01:48 23.03°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ea89000010b1 (Nordic TX) (all) (humi) (RX) 2026-12-06T23:06:49 42.73%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ea8900019080 (Nordic TX) (all) (pres) (RX) 2026-12-06T23:06:49 1025.28 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ea89000008d1 (Nordic TX) (all) (temp) (RX) 2026-12-06T23:06:49 22.57°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ebb5000010b8 (Nordic TX) (all) (humi) (RX) 2026-12-06T23:11:49 42.80%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ebb500019085 (Nordic TX) (all) (pres) (RX) 2026-12-06T23:11:49 1025.33 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ebb500000894 (Nordic TX) (all) (temp) (RX) 2026-12-06T23:11:49 21.96°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ece2000010d1 (Nordic TX) (all) (humi) (RX) 2026-12-06T23:16:50 43.05%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ece200019088 (Nordic TX) (all) (pres) (RX) 2026-12-06T23:16:50 1025.36 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ece200000839 (Nordic TX) (all) (temp) (RX) 2026-12-06T23:16:50 21.05°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ee0f0000116c (Nordic TX) (all) (humi) (RX) 2026-12-06T23:21:51 44.60%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ee0f0001908c (Nordic TX) (all) (pres) (RX) 2026-12-06T23:21:51 1025.40 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ee0f0000078b (Nordic TX) (all) (temp) (RX) 2026-12-06T23:21:51 19.31°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ef3b00001206 (Nordic TX) (all) (humi) (RX) 2026-12-06T23:26:51 46.14%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ef3b00019091 (Nordic TX) (all) (pres) (RX) 2026-12-06T23:26:51 1025.45 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ef3b0000070b (Nordic TX) (all) (temp) (RX) 2026-12-06T23:26:51 18.03°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15f06800001245 (Nordic TX) (all) (humi) (RX) 2026-12-06T23:31:52 46.77%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15f06800019082 (Nordic TX) (all) (pres) (RX) 2026-12-06T23:31:52 1025.30 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15f068000006b6 (Nordic TX) (all) (temp) (RX) 2026-12-06T23:31:52 17.18°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15f195000012c8 (Nordic TX) (all) (humi) (RX) 2026-12-06T23:36:53 48.08%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15f19500019077 (Nordic TX) (all) (pres) (RX) 2026-12-06T23:36:53 1025.19 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15f1950000064a (Nordic TX) (all) (temp) (RX) 2026-12-06T23:36:53 16.10°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15f2c200001347 (Nordic TX) (all) (humi) (RX) 2026-12-06T23:41:54 49.35%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15f2c20001907a (Nordic TX) (all) (pres) (RX) 2026-12-06T23:41:54 1025.22 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15f2c2000005e0 (Nordic TX) (all) (temp) (RX) 2026-12-06T23:41:54 15.04°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15f3ee000013dd (Nordic TX) (all) (humi) (RX) 2026-12-06T23:46:54 50.85%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15f3ee00019074 (Nordic TX) (all) (pres) (RX) 2026-12-06T23:46:54 1025.16 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15f3ee00000581 (Nordic TX) (all) (temp) (RX) 2026-12-06T23:46:54 14.09°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15f51b0000146a (Nordic TX) (all) (humi) (RX) 2026-12-06T23:51:55 52.26%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15f51b0001906f (Nordic TX) (all) (pres) (RX) 2026-12-06T23:51:55 1025.11 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15f51b0000052d (Nordic TX) (all) (temp) (RX) 2026-12-06T23:51:55 13.25°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15f64800001500 (Nordic TX) (all) (humi) (RX) 2026-12-06T23:56:56 53.76%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15f64800019069 (Nordic TX) (all) (pres) (RX) 2026-12-06T23:56:56 1025.05 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15f648000004e6 (Nordic TX) (all) (temp) (RX) 2026-12-06T23:56:56 12.54°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15f7740000158d (Nordic TX) (all) (humi) (RX) 2026-12-07T00:01:56 55.17%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15f77400019066 (Nordic TX) (all) (pres) (RX) 2026-12-07T00:01:56 1025.02 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15f774000004a4 (Nordic TX) (all) (temp) (RX) 2026-12-07T00:01:56 11.88°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15f8a100001604 (Nordic TX) (all) (humi) (RX) 2026-12-07T00:06:57 56.36%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15f8a100019061 (Nordic TX) (all) (pres) (RX) 2026-12-07T00:06:57 1024.97 hPa
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15f8a10000046b (Nordic TX) (all) (temp) (RX) 2026-12-07T00:06:57 11.31°C
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15f9ce00001679 (Nordic TX) (all) (humi) (RX) 2026-12-07T00:11:58 57.53%
[2026-12-07T15:26:36] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15f9ce0001907c (Nordic TX) (all) (pres) (RX) 2026-12-07T00:11:58 1025.24 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15f9ce00000438 (Nordic TX) (all) (temp) (RX) 2026-12-07T00:11:58 10.80°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15fafa000016d5 (Nordic TX) (all) (humi) (RX) 2026-12-07T00:16:58 58.45%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15fafa0001908a (Nordic TX) (all) (pres) (RX) 2026-12-07T00:16:58 1025.38 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15fafa0000040e (Nordic TX) (all) (temp) (RX) 2026-12-07T00:16:58 10.38°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15fc2700001730 (Nordic TX) (all) (humi) (RX) 2026-12-07T00:21:59 59.36%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15fc2700019099 (Nordic TX) (all) (pres) (RX) 2026-12-07T00:21:59 1025.53 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15fc27000003e6 (Nordic TX) (all) (temp) (RX) 2026-12-07T00:21:59 9.98°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15fd540000178c (Nordic TX) (all) (humi) (RX) 2026-12-07T00:27:00 60.28%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15fd540001908f (Nordic TX) (all) (pres) (RX) 2026-12-07T00:27:00 1025.43 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15fd54000003c3 (Nordic TX) (all) (temp) (RX) 2026-12-07T00:27:00 9.63°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15fe80000017c9 (Nordic TX) (all) (humi) (RX) 2026-12-07T00:32:00 60.89%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15fe800001907c (Nordic TX) (all) (pres) (RX) 2026-12-07T00:32:00 1025.24 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15fe80000003a4 (Nordic TX) (all) (temp) (RX) 2026-12-07T00:32:00 9.32°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b15ffad00001817 (Nordic TX) (all) (humi) (RX) 2026-12-07T00:37:01 61.67%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b15ffad00019070 (Nordic TX) (all) (pres) (RX) 2026-12-07T00:37:01 1025.12 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b15ffad00000389 (Nordic TX) (all) (temp) (RX) 2026-12-07T00:37:01 9.05°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1600da00001851 (Nordic TX) (all) (humi) (RX) 2026-12-07T00:42:02 62.25%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1600da0001907c (Nordic TX) (all) (pres) (RX) 2026-12-07T00:42:02 1025.24 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1600da00000374 (Nordic TX) (all) (temp) (RX) 2026-12-07T00:42:02 8.84°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1602060000186f (Nordic TX) (all) (humi) (RX) 2026-12-07T00:47:02 62.55%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16020600019084 (Nordic TX) (all) (pres) (RX) 2026-12-07T00:47:02 1025.32 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16020600000365 (Nordic TX) (all) (temp) (RX) 2026-12-07T00:47:02 8.69°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b160333000018a6 (Nordic TX) (all) (humi) (RX) 2026-12-07T00:52:03 63.10%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1603330001907d (Nordic TX) (all) (pres) (RX) 2026-12-07T00:52:03 1025.25 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16033300000358 (Nordic TX) (all) (temp) (RX) 2026-12-07T00:52:03 8.56°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b160460000018d5 (Nordic TX) (all) (humi) (RX) 2026-12-07T00:57:04 63.57%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1604600001907c (Nordic TX) (all) (pres) (RX) 2026-12-07T00:57:04 1025.24 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1604600000034a (Nordic TX) (all) (temp) (RX) 2026-12-07T00:57:04 8.42°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16058d0000190d (Nordic TX) (all) (humi) (RX) 2026-12-07T01:02:05 64.13%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16058d0001907e (Nordic TX) (all) (pres) (RX) 2026-12-07T01:02:05 1025.26 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16058d0000033f (Nordic TX) (all) (temp) (RX) 2026-12-07T01:02:05 8.31°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1606b90000191e (Nordic TX) (all) (humi) (RX) 2026-12-07T01:07:05 64.30%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1606b90001907d (Nordic TX) (all) (pres) (RX) 2026-12-07T01:07:05 1025.25 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1606b900000334 (Nordic TX) (all) (temp) (RX) 2026-12-07T01:07:05 8.20°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1607e600001964 (Nordic TX) (all) (humi) (RX) 2026-12-07T01:12:06 65.00%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1607e600019082 (Nordic TX) (all) (pres) (RX) 2026-12-07T01:12:06 1025.30 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1607e60000032c (Nordic TX) (all) (temp) (RX) 2026-12-07T01:12:06 8.12°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b160913000019a8 (Nordic TX) (all) (humi) (RX) 2026-12-07T01:17:07 65.68%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16091300019083 (Nordic TX) (all) (pres) (RX) 2026-12-07T01:17:07 1025.31 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16091300000325 (Nordic TX) (all) (temp) (RX) 2026-12-07T01:17:07 8.05°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b160a3f000019d1 (Nordic TX) (all) (humi) (RX) 2026-12-07T01:22:07 66.09%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b160a3f0001908d (Nordic TX) (all) (pres) (RX) 2026-12-07T01:22:07 1025.41 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b160a3f0000031f (Nordic TX) (all) (temp) (RX) 2026-12-07T01:22:07 7.99°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b160b6c000019f9 (Nordic TX) (all) (humi) (RX) 2026-12-07T01:27:08 66.49%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b160b6c00019092 (Nordic TX) (all) (pres) (RX) 2026-12-07T01:27:08 1025.46 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b160b6c0000031b (Nordic TX) (all) (temp) (RX) 2026-12-07T01:27:08 7.95°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b160c9900001a37 (Nordic TX) (all) (humi) (RX) 2026-12-07T01:32:09 67.11%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b160c990001908e (Nordic TX) (all) (pres) (RX) 2026-12-07T01:32:09 1025.42 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b160c9900000317 (Nordic TX) (all) (temp) (RX) 2026-12-07T01:32:09 7.91°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b160dc500001a51 (Nordic TX) (all) (humi) (RX) 2026-12-07T01:37:09 67.37%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b160dc500019084 (Nordic TX) (all) (pres) (RX) 2026-12-07T01:37:09 1025.32 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b160dc500000316 (Nordic TX) (all) (temp) (RX) 2026-12-07T01:37:09 7.90°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b160ef200001a71 (Nordic TX) (all) (humi) (RX) 2026-12-07T01:42:10 67.69%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b160ef200019085 (Nordic TX) (all) (pres) (RX) 2026-12-07T01:42:10 1025.33 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b160ef20000031a (Nordic TX) (all) (temp) (RX) 2026-12-07T01:42:10 7.94°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16101f00001a7a (Nordic TX) (all) (humi) (RX) 2026-12-07T01:47:11 67.78%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16101f00019075 (Nordic TX) (all) (pres) (RX) 2026-12-07T01:47:11 1025.17 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16101f00000323 (Nordic TX) (all) (temp) (RX) 2026-12-07T01:47:11 8.03°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16114b00001a7a (Nordic TX) (all) (humi) (RX) 2026-12-07T01:52:11 67.78%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16114b0001906c (Nordic TX) (all) (pres) (RX) 2026-12-07T01:52:11 1025.08 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16114b0000032b (Nordic TX) (all) (temp) (RX) 2026-12-07T01:52:11 8.11°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16127800001a7c (Nordic TX) (all) (humi) (RX) 2026-12-07T01:57:12 67.80%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16127800019069 (Nordic TX) (all) (pres) (RX) 2026-12-07T01:57:12 1025.05 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16127800000334 (Nordic TX) (all) (temp) (RX) 2026-12-07T01:57:12 8.20°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1613a500001a93 (Nordic TX) (all) (humi) (RX) 2026-12-07T02:02:13 68.03%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1613a500019076 (Nordic TX) (all) (pres) (RX) 2026-12-07T02:02:13 1025.18 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1613a50000033b (Nordic TX) (all) (temp) (RX) 2026-12-07T02:02:13 8.27°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1614d200001a9f (Nordic TX) (all) (humi) (RX) 2026-12-07T02:07:14 68.15%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1614d20001906b (Nordic TX) (all) (pres) (RX) 2026-12-07T02:07:14 1025.07 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1614d200000345 (Nordic TX) (all) (temp) (RX) 2026-12-07T02:07:14 8.37°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1615fe00001a8c (Nordic TX) (all) (humi) (RX) 2026-12-07T02:12:14 67.96%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1615fe0001905d (Nordic TX) (all) (pres) (RX) 2026-12-07T02:12:14 1024.93 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1615fe00000348 (Nordic TX) (all) (temp) (RX) 2026-12-07T02:12:14 8.40°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16172b00001a8c (Nordic TX) (all) (humi) (RX) 2026-12-07T02:17:15 67.96%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16172b00019047 (Nordic TX) (all) (pres) (RX) 2026-12-07T02:17:15 1024.71 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16172b00000343 (Nordic TX) (all) (temp) (RX) 2026-12-07T02:17:15 8.35°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16185800001a8d (Nordic TX) (all) (humi) (RX) 2026-12-07T02:22:16 67.97%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16185800019050 (Nordic TX) (all) (pres) (RX) 2026-12-07T02:22:16 1024.80 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1618580000033e (Nordic TX) (all) (temp) (RX) 2026-12-07T02:22:16 8.30°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16198400001a8e (Nordic TX) (all) (humi) (RX) 2026-12-07T02:27:16 67.98%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16198400019065 (Nordic TX) (all) (pres) (RX) 2026-12-07T02:27:16 1025.01 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16198400000339 (Nordic TX) (all) (temp) (RX) 2026-12-07T02:27:16 8.25°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b161ab100001a8d (Nordic TX) (all) (humi) (RX) 2026-12-07T02:32:17 67.97%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b161ab10001906d (Nordic TX) (all) (pres) (RX) 2026-12-07T02:32:17 1025.09 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b161ab100000337 (Nordic TX) (all) (temp) (RX) 2026-12-07T02:32:17 8.23°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b161bde00001a8e (Nordic TX) (all) (humi) (RX) 2026-12-07T02:37:18 67.98%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b161bde00019071 (Nordic TX) (all) (pres) (RX) 2026-12-07T02:37:18 1025.13 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b161bde0000033b (Nordic TX) (all) (temp) (RX) 2026-12-07T02:37:18 8.27°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b161d0a00001a80 (Nordic TX) (all) (humi) (RX) 2026-12-07T02:42:18 67.84%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b161d0a00019079 (Nordic TX) (all) (pres) (RX) 2026-12-07T02:42:18 1025.21 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b161d0a00000342 (Nordic TX) (all) (temp) (RX) 2026-12-07T02:42:18 8.34°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b161e3700001a8d (Nordic TX) (all) (humi) (RX) 2026-12-07T02:47:19 67.97%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b161e370001907a (Nordic TX) (all) (pres) (RX) 2026-12-07T02:47:19 1025.22 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b161e370000034d (Nordic TX) (all) (temp) (RX) 2026-12-07T02:47:19 8.45°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b161f6400001a7f (Nordic TX) (all) (humi) (RX) 2026-12-07T02:52:20 67.83%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b161f6400019075 (Nordic TX) (all) (pres) (RX) 2026-12-07T02:52:20 1025.17 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b161f6400000353 (Nordic TX) (all) (temp) (RX) 2026-12-07T02:52:20 8.51°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16209000001a72 (Nordic TX) (all) (humi) (RX) 2026-12-07T02:57:20 67.70%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1620900001906e (Nordic TX) (all) (pres) (RX) 2026-12-07T02:57:20 1025.10 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1620900000035a (Nordic TX) (all) (temp) (RX) 2026-12-07T02:57:20 8.58°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1621bd00001a7a (Nordic TX) (all) (humi) (RX) 2026-12-07T03:02:21 67.78%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1621bd00019070 (Nordic TX) (all) (pres) (RX) 2026-12-07T03:02:21 1025.12 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1621bd0000035c (Nordic TX) (all) (temp) (RX) 2026-12-07T03:02:21 8.60°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1622ea00001a79 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:07:22 67.77%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1622ea0001906b (Nordic TX) (all) (pres) (RX) 2026-12-07T03:07:22 1025.07 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1622ea00000362 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:07:22 8.66°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16241700001a69 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:12:23 67.61%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16241700019067 (Nordic TX) (all) (pres) (RX) 2026-12-07T03:12:23 1025.03 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16241700000364 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:12:23 8.68°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16254300001a74 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:17:23 67.72%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16254300019081 (Nordic TX) (all) (pres) (RX) 2026-12-07T03:17:23 1025.29 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16254300000363 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:17:23 8.67°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16267000001a73 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:22:24 67.71%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16267000019089 (Nordic TX) (all) (pres) (RX) 2026-12-07T03:22:24 1025.37 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16267000000366 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:22:24 8.70°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16279d00001a4c (Nordic TX) (all) (humi) (RX) 2026-12-07T03:27:25 67.32%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16279d0001909c (Nordic TX) (all) (pres) (RX) 2026-12-07T03:27:25 1025.56 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16279d0000036f (Nordic TX) (all) (temp) (RX) 2026-12-07T03:27:25 8.79°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1628c900001a12 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:32:25 66.74%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1628c90001909f (Nordic TX) (all) (pres) (RX) 2026-12-07T03:32:25 1025.59 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1628c900000375 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:32:25 8.85°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1629f6000019e5 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:37:26 66.29%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1629f6000190a2 (Nordic TX) (all) (pres) (RX) 2026-12-07T03:37:26 1025.62 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1629f600000378 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:37:26 8.88°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b162b23000019b3 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:42:27 65.79%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b162b23000190a0 (Nordic TX) (all) (pres) (RX) 2026-12-07T03:42:27 1025.60 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b162b2300000379 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:42:27 8.89°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b162c4f000019b3 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:47:27 65.79%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b162c4f00019098 (Nordic TX) (all) (pres) (RX) 2026-12-07T03:47:27 1025.52 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b162c4f00000378 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:47:27 8.88°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b162d7c000019b2 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:52:28 65.78%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b162d7c000190a4 (Nordic TX) (all) (pres) (RX) 2026-12-07T03:52:28 1025.64 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b162d7c00000377 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:52:28 8.87°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b162ea900001998 (Nordic TX) (all) (humi) (RX) 2026-12-07T03:57:29 65.52%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b162ea9000190ab (Nordic TX) (all) (pres) (RX) 2026-12-07T03:57:29 1025.71 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b162ea900000376 (Nordic TX) (all) (temp) (RX) 2026-12-07T03:57:29 8.86°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b162fd50000199d (Nordic TX) (all) (humi) (RX) 2026-12-07T04:02:29 65.57%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b162fd5000190af (Nordic TX) (all) (pres) (RX) 2026-12-07T04:02:29 1025.75 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b162fd500000375 (Nordic TX) (all) (temp) (RX) 2026-12-07T04:02:29 8.85°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1631020000199f (Nordic TX) (all) (humi) (RX) 2026-12-07T04:07:30 65.59%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b163102000190a4 (Nordic TX) (all) (pres) (RX) 2026-12-07T04:07:30 1025.64 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16310200000371 (Nordic TX) (all) (temp) (RX) 2026-12-07T04:07:30 8.81°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16322f000019ae (Nordic TX) (all) (humi) (RX) 2026-12-07T04:12:31 65.74%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16322f000190af (Nordic TX) (all) (pres) (RX) 2026-12-07T04:12:31 1025.75 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16322f0000036c (Nordic TX) (all) (temp) (RX) 2026-12-07T04:12:31 8.76°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16335c000019c8 (Nordic TX) (all) (humi) (RX) 2026-12-07T04:17:32 66.00%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16335c000190a9 (Nordic TX) (all) (pres) (RX) 2026-12-07T04:17:32 1025.69 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16335c00000366 (Nordic TX) (all) (temp) (RX) 2026-12-07T04:17:32 8.70°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b163488000019e0 (Nordic TX) (all) (humi) (RX) 2026-12-07T04:22:32 66.24%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1634880001909a (Nordic TX) (all) (pres) (RX) 2026-12-07T04:22:32 1025.54 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1634880000035b (Nordic TX) (all) (temp) (RX) 2026-12-07T04:22:32 8.59°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1635b500001a09 (Nordic TX) (all) (humi) (RX) 2026-12-07T04:27:33 66.65%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1635b500019085 (Nordic TX) (all) (pres) (RX) 2026-12-07T04:27:33 1025.33 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1635b50000034f (Nordic TX) (all) (temp) (RX) 2026-12-07T04:27:33 8.47°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1636e200001a3e (Nordic TX) (all) (humi) (RX) 2026-12-07T04:32:34 67.18%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1636e20001907f (Nordic TX) (all) (pres) (RX) 2026-12-07T04:32:34 1025.27 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1636e200000344 (Nordic TX) (all) (temp) (RX) 2026-12-07T04:32:34 8.36°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16380e00001a5e (Nordic TX) (all) (humi) (RX) 2026-12-07T04:37:34 67.50%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16380e00019078 (Nordic TX) (all) (pres) (RX) 2026-12-07T04:37:34 1025.20 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16380e00000341 (Nordic TX) (all) (temp) (RX) 2026-12-07T04:37:34 8.33°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16393b00001a7c (Nordic TX) (all) (humi) (RX) 2026-12-07T04:42:35 67.80%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16393b00019078 (Nordic TX) (all) (pres) (RX) 2026-12-07T04:42:35 1025.20 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16393b0000034a (Nordic TX) (all) (temp) (RX) 2026-12-07T04:42:35 8.42°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b163a6800001a77 (Nordic TX) (all) (humi) (RX) 2026-12-07T04:47:36 67.75%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b163a6800019071 (Nordic TX) (all) (pres) (RX) 2026-12-07T04:47:36 1025.13 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b163a6800000350 (Nordic TX) (all) (temp) (RX) 2026-12-07T04:47:36 8.48°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b163b9400001a7d (Nordic TX) (all) (humi) (RX) 2026-12-07T04:52:36 67.81%
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b163b9400019084 (Nordic TX) (all) (pres) (RX) 2026-12-07T04:52:36 1025.32 hPa
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b163b9400000350 (Nordic TX) (all) (temp) (RX) 2026-12-07T04:52:36 8.48°C
[2026-12-07T15:26:37] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b163cc100001aa1 (Nordic TX) (all) (humi) (RX) 2026-12-07T04:57:37 68.17%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b163cc100019091 (Nordic TX) (all) (pres) (RX) 2026-12-07T04:57:37 1025.45 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b163cc10000034c (Nordic TX) (all) (temp) (RX) 2026-12-07T04:57:37 8.44°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b163dee00001abd (Nordic TX) (all) (humi) (RX) 2026-12-07T05:02:38 68.45%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b163dee000190a1 (Nordic TX) (all) (pres) (RX) 2026-12-07T05:02:38 1025.61 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b163dee0000034f (Nordic TX) (all) (temp) (RX) 2026-12-07T05:02:38 8.47°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b163f1a00001ad1 (Nordic TX) (all) (humi) (RX) 2026-12-07T05:07:38 68.65%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b163f1a000190b8 (Nordic TX) (all) (pres) (RX) 2026-12-07T05:07:38 1025.84 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b163f1a00000355 (Nordic TX) (all) (temp) (RX) 2026-12-07T05:07:38 8.53°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16404700001ade (Nordic TX) (all) (humi) (RX) 2026-12-07T05:12:39 68.78%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b164047000190b8 (Nordic TX) (all) (pres) (RX) 2026-12-07T05:12:39 1025.84 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1640470000035e (Nordic TX) (all) (temp) (RX) 2026-12-07T05:12:39 8.62°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16417400001ae5 (Nordic TX) (all) (humi) (RX) 2026-12-07T05:17:40 68.85%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b164174000190a8 (Nordic TX) (all) (pres) (RX) 2026-12-07T05:17:40 1025.68 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16417400000362 (Nordic TX) (all) (temp) (RX) 2026-12-07T05:17:40 8.66°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1642a000001af6 (Nordic TX) (all) (humi) (RX) 2026-12-07T05:22:40 69.02%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1642a00001909e (Nordic TX) (all) (pres) (RX) 2026-12-07T05:22:40 1025.58 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1642a000000362 (Nordic TX) (all) (temp) (RX) 2026-12-07T05:22:40 8.66°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1643cd00001b16 (Nordic TX) (all) (humi) (RX) 2026-12-07T05:27:41 69.34%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1643cd00019099 (Nordic TX) (all) (pres) (RX) 2026-12-07T05:27:41 1025.53 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1643cd0000035b (Nordic TX) (all) (temp) (RX) 2026-12-07T05:27:41 8.59°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1644fa00001b3c (Nordic TX) (all) (humi) (RX) 2026-12-07T05:32:42 69.72%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1644fa0001909c (Nordic TX) (all) (pres) (RX) 2026-12-07T05:32:42 1025.56 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1644fa00000353 (Nordic TX) (all) (temp) (RX) 2026-12-07T05:32:42 8.51°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16462700001b5b (Nordic TX) (all) (humi) (RX) 2026-12-07T05:37:43 70.03%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1646270001909d (Nordic TX) (all) (pres) (RX) 2026-12-07T05:37:43 1025.57 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16462700000356 (Nordic TX) (all) (temp) (RX) 2026-12-07T05:37:43 8.54°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16475300001b64 (Nordic TX) (all) (humi) (RX) 2026-12-07T05:42:43 70.12%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1647530001908c (Nordic TX) (all) (pres) (RX) 2026-12-07T05:42:43 1025.40 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1647530000035e (Nordic TX) (all) (temp) (RX) 2026-12-07T05:42:43 8.62°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16488000001b6c (Nordic TX) (all) (humi) (RX) 2026-12-07T05:47:44 70.20%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16488000019087 (Nordic TX) (all) (pres) (RX) 2026-12-07T05:47:44 1025.35 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16488000000363 (Nordic TX) (all) (temp) (RX) 2026-12-07T05:47:44 8.67°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1649ad00001b6d (Nordic TX) (all) (humi) (RX) 2026-12-07T05:52:45 70.21%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1649ad00019087 (Nordic TX) (all) (pres) (RX) 2026-12-07T05:52:45 1025.35 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1649ad00000369 (Nordic TX) (all) (temp) (RX) 2026-12-07T05:52:45 8.73°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b164ad900001b65 (Nordic TX) (all) (humi) (RX) 2026-12-07T05:57:45 70.13%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b164ad90001908e (Nordic TX) (all) (pres) (RX) 2026-12-07T05:57:45 1025.42 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b164ad90000036c (Nordic TX) (all) (temp) (RX) 2026-12-07T05:57:45 8.76°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b164c0600001b71 (Nordic TX) (all) (humi) (RX) 2026-12-07T06:02:46 70.25%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b164c060001909f (Nordic TX) (all) (pres) (RX) 2026-12-07T06:02:46 1025.59 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b164c0600000372 (Nordic TX) (all) (temp) (RX) 2026-12-07T06:02:46 8.82°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b164d3300001b5d (Nordic TX) (all) (humi) (RX) 2026-12-07T06:07:47 70.05%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b164d33000190bc (Nordic TX) (all) (pres) (RX) 2026-12-07T06:07:47 1025.88 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b164d3300000379 (Nordic TX) (all) (temp) (RX) 2026-12-07T06:07:47 8.89°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b164e5f00001b59 (Nordic TX) (all) (humi) (RX) 2026-12-07T06:12:47 70.01%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b164e5f000190c9 (Nordic TX) (all) (pres) (RX) 2026-12-07T06:12:47 1026.01 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b164e5f0000037d (Nordic TX) (all) (temp) (RX) 2026-12-07T06:12:47 8.93°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b164f8c00001b53 (Nordic TX) (all) (humi) (RX) 2026-12-07T06:17:48 69.95%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b164f8c000190d5 (Nordic TX) (all) (pres) (RX) 2026-12-07T06:17:48 1026.13 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b164f8c00000380 (Nordic TX) (all) (temp) (RX) 2026-12-07T06:17:48 8.96°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1650b900001b45 (Nordic TX) (all) (humi) (RX) 2026-12-07T06:22:49 69.81%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1650b9000190db (Nordic TX) (all) (pres) (RX) 2026-12-07T06:22:49 1026.19 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1650b900000385 (Nordic TX) (all) (temp) (RX) 2026-12-07T06:22:49 9.01°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1651e500001b4a (Nordic TX) (all) (humi) (RX) 2026-12-07T06:27:49 69.86%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1651e5000190d8 (Nordic TX) (all) (pres) (RX) 2026-12-07T06:27:49 1026.16 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1651e500000388 (Nordic TX) (all) (temp) (RX) 2026-12-07T06:27:49 9.04°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16531200001b4f (Nordic TX) (all) (humi) (RX) 2026-12-07T06:32:50 69.91%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b165312000190de (Nordic TX) (all) (pres) (RX) 2026-12-07T06:32:50 1026.22 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1653120000038a (Nordic TX) (all) (temp) (RX) 2026-12-07T06:32:50 9.06°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16543f00001b52 (Nordic TX) (all) (humi) (RX) 2026-12-07T06:37:51 69.94%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16543f000190d7 (Nordic TX) (all) (pres) (RX) 2026-12-07T06:37:51 1026.15 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16543f0000038c (Nordic TX) (all) (temp) (RX) 2026-12-07T06:37:51 9.08°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16556c00001b57 (Nordic TX) (all) (humi) (RX) 2026-12-07T06:42:52 69.99%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16556c000190d0 (Nordic TX) (all) (pres) (RX) 2026-12-07T06:42:52 1026.08 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16556c00000391 (Nordic TX) (all) (temp) (RX) 2026-12-07T06:42:52 9.13°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16569800001b54 (Nordic TX) (all) (humi) (RX) 2026-12-07T06:47:52 69.96%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b165698000190c9 (Nordic TX) (all) (pres) (RX) 2026-12-07T06:47:52 1026.01 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16569800000394 (Nordic TX) (all) (temp) (RX) 2026-12-07T06:47:52 9.16°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1657c500001b4f (Nordic TX) (all) (humi) (RX) 2026-12-07T06:52:53 69.91%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1657c5000190c4 (Nordic TX) (all) (pres) (RX) 2026-12-07T06:52:53 1025.96 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1657c500000398 (Nordic TX) (all) (temp) (RX) 2026-12-07T06:52:53 9.20°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1658f200001b3e (Nordic TX) (all) (humi) (RX) 2026-12-07T06:57:54 69.74%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1658f2000190ca (Nordic TX) (all) (pres) (RX) 2026-12-07T06:57:54 1026.02 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1658f20000039d (Nordic TX) (all) (temp) (RX) 2026-12-07T06:57:54 9.25°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b165a1e00001b2c (Nordic TX) (all) (humi) (RX) 2026-12-07T07:02:54 69.56%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b165a1e000190de (Nordic TX) (all) (pres) (RX) 2026-12-07T07:02:54 1026.22 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b165a1e000003a3 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:02:54 9.31°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b165b4b00001b22 (Nordic TX) (all) (humi) (RX) 2026-12-07T07:07:55 69.46%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b165b4b000190ed (Nordic TX) (all) (pres) (RX) 2026-12-07T07:07:55 1026.37 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b165b4b000003a9 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:07:55 9.37°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b165c7800001b1e (Nordic TX) (all) (humi) (RX) 2026-12-07T07:12:56 69.42%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b165c78000190f2 (Nordic TX) (all) (pres) (RX) 2026-12-07T07:12:56 1026.42 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b165c78000003aa (Nordic TX) (all) (temp) (RX) 2026-12-07T07:12:56 9.38°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b165da400001b0d (Nordic TX) (all) (humi) (RX) 2026-12-07T07:17:56 69.25%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b165da4000190f9 (Nordic TX) (all) (pres) (RX) 2026-12-07T07:17:56 1026.49 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b165da4000003ac (Nordic TX) (all) (temp) (RX) 2026-12-07T07:17:56 9.40°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b165ed100001b15 (Nordic TX) (all) (humi) (RX) 2026-12-07T07:22:57 69.33%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b165ed1000190fc (Nordic TX) (all) (pres) (RX) 2026-12-07T07:22:57 1026.52 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b165ed1000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:22:57 9.45°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b165ffe00001b1d (Nordic TX) (all) (humi) (RX) 2026-12-07T07:27:58 69.41%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b165ffe00019105 (Nordic TX) (all) (pres) (RX) 2026-12-07T07:27:58 1026.61 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b165ffe000003b2 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:27:58 9.46°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16612a00001b20 (Nordic TX) (all) (humi) (RX) 2026-12-07T07:32:58 69.44%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16612a0001910e (Nordic TX) (all) (pres) (RX) 2026-12-07T07:32:58 1026.70 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16612a000003b5 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:32:58 9.49°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16625700001b40 (Nordic TX) (all) (humi) (RX) 2026-12-07T07:37:59 69.76%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1662570001911a (Nordic TX) (all) (pres) (RX) 2026-12-07T07:37:59 1026.82 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b166257000003b7 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:37:59 9.51°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16638400001b65 (Nordic TX) (all) (humi) (RX) 2026-12-07T07:43:00 70.13%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1663840001911d (Nordic TX) (all) (pres) (RX) 2026-12-07T07:43:00 1026.85 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b166384000003b6 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:43:00 9.50°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1664b100001b73 (Nordic TX) (all) (humi) (RX) 2026-12-07T07:48:01 70.27%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1664b10001911e (Nordic TX) (all) (pres) (RX) 2026-12-07T07:48:01 1026.86 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1664b1000003b7 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:48:01 9.51°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1665dd00001b92 (Nordic TX) (all) (humi) (RX) 2026-12-07T07:53:01 70.58%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1665dd00019112 (Nordic TX) (all) (pres) (RX) 2026-12-07T07:53:01 1026.74 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1665dd000003b5 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:53:01 9.49°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16670a00001bb3 (Nordic TX) (all) (humi) (RX) 2026-12-07T07:58:02 70.91%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16670a0001911d (Nordic TX) (all) (pres) (RX) 2026-12-07T07:58:02 1026.85 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16670a000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T07:58:02 9.45°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16683700001bc5 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:03:03 71.09%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1668370001911e (Nordic TX) (all) (pres) (RX) 2026-12-07T08:03:03 1026.86 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b166837000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T08:03:03 9.41°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16696300001bdb (Nordic TX) (all) (humi) (RX) 2026-12-07T08:08:03 71.31%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16696300019119 (Nordic TX) (all) (pres) (RX) 2026-12-07T08:08:03 1026.81 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b166963000003ac (Nordic TX) (all) (temp) (RX) 2026-12-07T08:08:03 9.40°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b166a9000001be9 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:13:04 71.45%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b166a900001910e (Nordic TX) (all) (pres) (RX) 2026-12-07T08:13:04 1026.70 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b166a90000003a8 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:13:04 9.36°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b166bbd00001be7 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:18:05 71.43%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b166bbd00019111 (Nordic TX) (all) (pres) (RX) 2026-12-07T08:18:05 1026.73 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b166bbd000003a6 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:18:05 9.34°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b166ce900001bf7 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:23:05 71.59%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b166ce90001911d (Nordic TX) (all) (pres) (RX) 2026-12-07T08:23:05 1026.85 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b166ce9000003a4 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:23:05 9.32°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b166e1600001c06 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:28:06 71.74%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b166e160001911e (Nordic TX) (all) (pres) (RX) 2026-12-07T08:28:06 1026.86 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b166e16000003a2 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:28:06 9.30°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b166f4300001c09 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:33:07 71.77%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b166f4300019122 (Nordic TX) (all) (pres) (RX) 2026-12-07T08:33:07 1026.90 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b166f43000003a2 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:33:07 9.30°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16706f00001c15 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:38:07 71.89%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16706f0001911f (Nordic TX) (all) (pres) (RX) 2026-12-07T08:38:07 1026.87 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16706f000003a3 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:38:07 9.31°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16719c00001c21 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:43:08 72.01%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16719c00019120 (Nordic TX) (all) (pres) (RX) 2026-12-07T08:43:08 1026.88 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16719c000003a4 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:43:08 9.32°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1672c900001c28 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:48:09 72.08%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1672c90001911c (Nordic TX) (all) (pres) (RX) 2026-12-07T08:48:09 1026.84 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1672c9000003a6 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:48:09 9.34°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1673f600001c2f (Nordic TX) (all) (humi) (RX) 2026-12-07T08:53:10 72.15%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1673f60001911a (Nordic TX) (all) (pres) (RX) 2026-12-07T08:53:10 1026.82 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1673f6000003a6 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:53:10 9.34°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16752200001c38 (Nordic TX) (all) (humi) (RX) 2026-12-07T08:58:10 72.24%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1675220001911f (Nordic TX) (all) (pres) (RX) 2026-12-07T08:58:10 1026.87 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b167522000003a9 (Nordic TX) (all) (temp) (RX) 2026-12-07T08:58:10 9.37°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16764f00001c37 (Nordic TX) (all) (humi) (RX) 2026-12-07T09:03:11 72.23%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16764f0001911c (Nordic TX) (all) (pres) (RX) 2026-12-07T09:03:11 1026.84 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16764f000003aa (Nordic TX) (all) (temp) (RX) 2026-12-07T09:03:11 9.38°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16777c00001c40 (Nordic TX) (all) (humi) (RX) 2026-12-07T09:08:12 72.32%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16777c0001911b (Nordic TX) (all) (pres) (RX) 2026-12-07T09:08:12 1026.83 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16777c000003a9 (Nordic TX) (all) (temp) (RX) 2026-12-07T09:08:12 9.37°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1678a800001c4d (Nordic TX) (all) (humi) (RX) 2026-12-07T09:13:12 72.45%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1678a800019121 (Nordic TX) (all) (pres) (RX) 2026-12-07T09:13:12 1026.89 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1678a8000003aa (Nordic TX) (all) (temp) (RX) 2026-12-07T09:13:12 9.38°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1679d500001c48 (Nordic TX) (all) (humi) (RX) 2026-12-07T09:18:13 72.40%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1679d50001912e (Nordic TX) (all) (pres) (RX) 2026-12-07T09:18:13 1027.02 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1679d5000003aa (Nordic TX) (all) (temp) (RX) 2026-12-07T09:18:13 9.38°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b167b0200001c51 (Nordic TX) (all) (humi) (RX) 2026-12-07T09:23:14 72.49%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b167b0200019134 (Nordic TX) (all) (pres) (RX) 2026-12-07T09:23:14 1027.08 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b167b02000003ac (Nordic TX) (all) (temp) (RX) 2026-12-07T09:23:14 9.40°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b167c2e00001c51 (Nordic TX) (all) (humi) (RX) 2026-12-07T09:28:14 72.49%
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b167c2e00019131 (Nordic TX) (all) (pres) (RX) 2026-12-07T09:28:14 1027.05 hPa
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b167c2e000003ac (Nordic TX) (all) (temp) (RX) 2026-12-07T09:28:14 9.40°C
[2026-12-07T15:26:38] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b167d5b00001c53 (Nordic TX) (all) (humi) (RX) 2026-12-07T09:33:15 72.51%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b167d5b0001912f (Nordic TX) (all) (pres) (RX) 2026-12-07T09:33:15 1027.03 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b167d5b000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T09:33:15 9.41°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b167e8800001c65 (Nordic TX) (all) (humi) (RX) 2026-12-07T09:38:16 72.69%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b167e8800019134 (Nordic TX) (all) (pres) (RX) 2026-12-07T09:38:16 1027.08 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b167e88000003ac (Nordic TX) (all) (temp) (RX) 2026-12-07T09:38:16 9.40°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b167fb400001c66 (Nordic TX) (all) (humi) (RX) 2026-12-07T09:43:16 72.70%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b167fb400019134 (Nordic TX) (all) (pres) (RX) 2026-12-07T09:43:16 1027.08 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b167fb4000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T09:43:16 9.41°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1680e100001c5c (Nordic TX) (all) (humi) (RX) 2026-12-07T09:48:17 72.60%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1680e10001913b (Nordic TX) (all) (pres) (RX) 2026-12-07T09:48:17 1027.15 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1680e1000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T09:48:17 9.41°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16820e00001c64 (Nordic TX) (all) (humi) (RX) 2026-12-07T09:53:18 72.68%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16820e00019149 (Nordic TX) (all) (pres) (RX) 2026-12-07T09:53:18 1027.29 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16820e000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T09:53:18 9.41°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16833a00001c5e (Nordic TX) (all) (humi) (RX) 2026-12-07T09:58:18 72.62%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16833a00019147 (Nordic TX) (all) (pres) (RX) 2026-12-07T09:58:18 1027.27 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16833a000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T09:58:18 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16846700001c4f (Nordic TX) (all) (humi) (RX) 2026-12-07T10:03:19 72.47%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16846700019147 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:03:19 1027.27 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b168467000003b2 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:03:19 9.46°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16859400001c56 (Nordic TX) (all) (humi) (RX) 2026-12-07T10:08:20 72.54%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16859400019149 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:08:20 1027.29 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b168594000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:08:20 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1686c100001c5c (Nordic TX) (all) (humi) (RX) 2026-12-07T10:13:21 72.60%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1686c100019153 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:13:21 1027.39 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1686c1000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:13:21 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1687ed00001c55 (Nordic TX) (all) (humi) (RX) 2026-12-07T10:18:21 72.53%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1687ed00019158 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:18:21 1027.44 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1687ed000003b2 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:18:21 9.46°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16891a00001c61 (Nordic TX) (all) (humi) (RX) 2026-12-07T10:23:22 72.65%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16891a0001915c (Nordic TX) (all) (pres) (RX) 2026-12-07T10:23:22 1027.48 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16891a000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:23:22 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b168a4700001c62 (Nordic TX) (all) (humi) (RX) 2026-12-07T10:28:23 72.66%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b168a4700019155 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:28:23 1027.41 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b168a47000003b4 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:28:23 9.48°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b168b7300001c64 (Nordic TX) (all) (humi) (RX) 2026-12-07T10:33:23 72.68%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b168b7300019156 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:33:23 1027.42 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b168b73000003b3 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:33:23 9.47°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b168ca000001c71 (Nordic TX) (all) (humi) (RX) 2026-12-07T10:38:24 72.81%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b168ca000019153 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:38:24 1027.39 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b168ca0000003b4 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:38:24 9.48°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b168dcd00001c74 (Nordic TX) (all) (humi) (RX) 2026-12-07T10:43:25 72.84%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b168dcd00019154 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:43:25 1027.40 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b168dcd000003b2 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:43:25 9.46°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b168ef900001c7c (Nordic TX) (all) (humi) (RX) 2026-12-07T10:48:25 72.92%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b168ef900019156 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:48:25 1027.42 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b168ef9000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:48:25 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16902600001c8a (Nordic TX) (all) (humi) (RX) 2026-12-07T10:53:26 73.06%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16902600019154 (Nordic TX) (all) (pres) (RX) 2026-12-07T10:53:26 1027.40 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b169026000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:53:26 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16915300001c8a (Nordic TX) (all) (humi) (RX) 2026-12-07T10:58:27 73.06%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1691530001914b (Nordic TX) (all) (pres) (RX) 2026-12-07T10:58:27 1027.31 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b169153000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T10:58:27 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16927f00001c8c (Nordic TX) (all) (humi) (RX) 2026-12-07T11:03:27 73.08%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16927f00019154 (Nordic TX) (all) (pres) (RX) 2026-12-07T11:03:27 1027.40 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16927f000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T11:03:27 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1693ac00001c97 (Nordic TX) (all) (humi) (RX) 2026-12-07T11:08:28 73.19%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1693ac00019154 (Nordic TX) (all) (pres) (RX) 2026-12-07T11:08:28 1027.40 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1693ac000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T11:08:28 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1694d900001c9d (Nordic TX) (all) (humi) (RX) 2026-12-07T11:13:29 73.25%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1694d90001915d (Nordic TX) (all) (pres) (RX) 2026-12-07T11:13:29 1027.49 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1694d9000003b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T11:13:29 9.45°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16960600001c9c (Nordic TX) (all) (humi) (RX) 2026-12-07T11:18:30 73.24%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1696060001915c (Nordic TX) (all) (pres) (RX) 2026-12-07T11:18:30 1027.48 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b169606000003b0 (Nordic TX) (all) (temp) (RX) 2026-12-07T11:18:30 9.44°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16973200001cad (Nordic TX) (all) (humi) (RX) 2026-12-07T11:23:30 73.41%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1697320001915b (Nordic TX) (all) (pres) (RX) 2026-12-07T11:23:30 1027.47 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b169732000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T11:23:30 9.41°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16985f00001caf (Nordic TX) (all) (humi) (RX) 2026-12-07T11:28:31 73.43%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16985f00019163 (Nordic TX) (all) (pres) (RX) 2026-12-07T11:28:31 1027.55 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16985f000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T11:28:31 9.41°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16998c00001ca7 (Nordic TX) (all) (humi) (RX) 2026-12-07T11:33:32 73.35%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16998c0001915e (Nordic TX) (all) (pres) (RX) 2026-12-07T11:33:32 1027.50 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16998c000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T11:33:32 9.41°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b169ab800001cb5 (Nordic TX) (all) (humi) (RX) 2026-12-07T11:38:32 73.49%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b169ab800019161 (Nordic TX) (all) (pres) (RX) 2026-12-07T11:38:32 1027.53 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b169ab8000003ae (Nordic TX) (all) (temp) (RX) 2026-12-07T11:38:32 9.42°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b169be500001cbb (Nordic TX) (all) (humi) (RX) 2026-12-07T11:43:33 73.55%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b169be50001915d (Nordic TX) (all) (pres) (RX) 2026-12-07T11:43:33 1027.49 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b169be5000003b0 (Nordic TX) (all) (temp) (RX) 2026-12-07T11:43:33 9.44°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b169d1200001caf (Nordic TX) (all) (humi) (RX) 2026-12-07T11:48:34 73.43%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b169d120001915d (Nordic TX) (all) (pres) (RX) 2026-12-07T11:48:34 1027.49 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b169d12000003af (Nordic TX) (all) (temp) (RX) 2026-12-07T11:48:34 9.43°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b169e3e00001cc1 (Nordic TX) (all) (humi) (RX) 2026-12-07T11:53:34 73.61%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b169e3e00019152 (Nordic TX) (all) (pres) (RX) 2026-12-07T11:53:34 1027.38 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b169e3e000003b0 (Nordic TX) (all) (temp) (RX) 2026-12-07T11:53:34 9.44°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b169f6b00001cc3 (Nordic TX) (all) (humi) (RX) 2026-12-07T11:58:35 73.63%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b169f6b0001914c (Nordic TX) (all) (pres) (RX) 2026-12-07T11:58:35 1027.32 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b169f6b000003b2 (Nordic TX) (all) (temp) (RX) 2026-12-07T11:58:35 9.46°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16a09800001cb8 (Nordic TX) (all) (humi) (RX) 2026-12-07T12:03:36 73.52%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16a0980001914b (Nordic TX) (all) (pres) (RX) 2026-12-07T12:03:36 1027.31 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16a098000003b3 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:03:36 9.47°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16a1c400001cc0 (Nordic TX) (all) (humi) (RX) 2026-12-07T12:08:36 73.60%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16a1c40001914c (Nordic TX) (all) (pres) (RX) 2026-12-07T12:08:36 1027.32 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16a1c4000003b3 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:08:36 9.47°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16a2f100001cb9 (Nordic TX) (all) (humi) (RX) 2026-12-07T12:13:37 73.53%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16a2f10001914f (Nordic TX) (all) (pres) (RX) 2026-12-07T12:13:37 1027.35 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16a2f1000003b4 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:13:37 9.48°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16a41e00001ca5 (Nordic TX) (all) (humi) (RX) 2026-12-07T12:18:38 73.33%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16a41e0001914a (Nordic TX) (all) (pres) (RX) 2026-12-07T12:18:38 1027.30 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16a41e000003b4 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:18:38 9.48°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16a54b00001ca7 (Nordic TX) (all) (humi) (RX) 2026-12-07T12:23:39 73.35%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16a54b00019148 (Nordic TX) (all) (pres) (RX) 2026-12-07T12:23:39 1027.28 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16a54b000003b4 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:23:39 9.48°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16a67700001ca4 (Nordic TX) (all) (humi) (RX) 2026-12-07T12:28:39 73.32%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16a67700019140 (Nordic TX) (all) (pres) (RX) 2026-12-07T12:28:39 1027.20 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16a677000003b6 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:28:39 9.50°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16a7a400001c92 (Nordic TX) (all) (humi) (RX) 2026-12-07T12:33:40 73.14%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16a7a40001913b (Nordic TX) (all) (pres) (RX) 2026-12-07T12:33:40 1027.15 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16a7a4000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:33:40 9.52°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16a8d100001c9c (Nordic TX) (all) (humi) (RX) 2026-12-07T12:38:41 73.24%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16a8d10001913c (Nordic TX) (all) (pres) (RX) 2026-12-07T12:38:41 1027.16 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16a8d1000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:38:41 9.52°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16a9fd00001c99 (Nordic TX) (all) (humi) (RX) 2026-12-07T12:43:41 73.21%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16a9fd0001913f (Nordic TX) (all) (pres) (RX) 2026-12-07T12:43:41 1027.19 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16a9fd000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:43:41 9.52°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ab2a00001c8a (Nordic TX) (all) (humi) (RX) 2026-12-07T12:48:42 73.06%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ab2a00019140 (Nordic TX) (all) (pres) (RX) 2026-12-07T12:48:42 1027.20 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ab2a000003b9 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:48:42 9.53°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ac5700001c8d (Nordic TX) (all) (humi) (RX) 2026-12-07T12:53:43 73.09%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ac570001913f (Nordic TX) (all) (pres) (RX) 2026-12-07T12:53:43 1027.19 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ac57000003b9 (Nordic TX) (all) (temp) (RX) 2026-12-07T12:53:43 9.53°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ad8300001c89 (Nordic TX) (all) (humi) (RX) 2026-12-07T12:58:43 73.05%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ad8300019147 (Nordic TX) (all) (pres) (RX) 2026-12-07T12:58:43 1027.27 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ad83000003bb (Nordic TX) (all) (temp) (RX) 2026-12-07T12:58:43 9.55°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16aeb000001c80 (Nordic TX) (all) (humi) (RX) 2026-12-07T13:03:44 72.96%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16aeb000019153 (Nordic TX) (all) (pres) (RX) 2026-12-07T13:03:44 1027.39 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16aeb0000003b9 (Nordic TX) (all) (temp) (RX) 2026-12-07T13:03:44 9.53°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16afdd00001c81 (Nordic TX) (all) (humi) (RX) 2026-12-07T13:08:45 72.97%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16afdd00019157 (Nordic TX) (all) (pres) (RX) 2026-12-07T13:08:45 1027.43 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16afdd000003ba (Nordic TX) (all) (temp) (RX) 2026-12-07T13:08:45 9.54°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16b10900001c81 (Nordic TX) (all) (humi) (RX) 2026-12-07T13:13:45 72.97%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16b10900019153 (Nordic TX) (all) (pres) (RX) 2026-12-07T13:13:45 1027.39 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16b109000003bb (Nordic TX) (all) (temp) (RX) 2026-12-07T13:13:45 9.55°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16b23600001c75 (Nordic TX) (all) (humi) (RX) 2026-12-07T13:18:46 72.85%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16b23600019150 (Nordic TX) (all) (pres) (RX) 2026-12-07T13:18:46 1027.36 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16b236000003bb (Nordic TX) (all) (temp) (RX) 2026-12-07T13:18:46 9.55°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16b36300001c78 (Nordic TX) (all) (humi) (RX) 2026-12-07T13:23:47 72.88%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16b36300019149 (Nordic TX) (all) (pres) (RX) 2026-12-07T13:23:47 1027.29 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16b363000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-07T13:23:47 9.52°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16b49000001c7d (Nordic TX) (all) (humi) (RX) 2026-12-07T13:28:48 72.93%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16b4900001914d (Nordic TX) (all) (pres) (RX) 2026-12-07T13:28:48 1027.33 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16b490000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-07T13:28:48 9.52°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16b5bc00001c77 (Nordic TX) (all) (humi) (RX) 2026-12-07T13:33:48 72.87%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16b5bc0001914e (Nordic TX) (all) (pres) (RX) 2026-12-07T13:33:48 1027.34 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16b5bc000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-07T13:33:48 9.52°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16b6e900001c7f (Nordic TX) (all) (humi) (RX) 2026-12-07T13:38:49 72.95%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16b6e90001914d (Nordic TX) (all) (pres) (RX) 2026-12-07T13:38:49 1027.33 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16b6e9000003b6 (Nordic TX) (all) (temp) (RX) 2026-12-07T13:38:49 9.50°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16b81600001c85 (Nordic TX) (all) (humi) (RX) 2026-12-07T13:43:50 73.01%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16b8160001914f (Nordic TX) (all) (pres) (RX) 2026-12-07T13:43:50 1027.35 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16b816000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-07T13:43:50 9.52°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16b94200001c80 (Nordic TX) (all) (humi) (RX) 2026-12-07T13:48:50 72.96%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16b94200019154 (Nordic TX) (all) (pres) (RX) 2026-12-07T13:48:50 1027.40 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16b942000003b6 (Nordic TX) (all) (temp) (RX) 2026-12-07T13:48:50 9.50°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ba6f00001c8b (Nordic TX) (all) (humi) (RX) 2026-12-07T13:53:51 73.07%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ba6f00019160 (Nordic TX) (all) (pres) (RX) 2026-12-07T13:53:51 1027.52 hPa
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ba6f000003b6 (Nordic TX) (all) (temp) (RX) 2026-12-07T13:53:51 9.50°C
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16bb9c00001c8d (Nordic TX) (all) (humi) (RX) 2026-12-07T13:58:52 73.09%
[2026-12-07T15:26:39] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16bb9c00019168 (Nordic TX) (all) (pres) (RX) 2026-12-07T13:58:52 1027.60 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16bb9c000003b6 (Nordic TX) (all) (temp) (RX) 2026-12-07T13:58:52 9.50°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16bcc800001c7b (Nordic TX) (all) (humi) (RX) 2026-12-07T14:03:52 72.91%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16bcc80001916a (Nordic TX) (all) (pres) (RX) 2026-12-07T14:03:52 1027.62 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16bcc8000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:03:52 9.52°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16bdf500001c78 (Nordic TX) (all) (humi) (RX) 2026-12-07T14:08:53 72.88%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16bdf500019168 (Nordic TX) (all) (pres) (RX) 2026-12-07T14:08:53 1027.60 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16bdf5000003b7 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:08:53 9.51°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16bf2200001c70 (Nordic TX) (all) (humi) (RX) 2026-12-07T14:13:54 72.80%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16bf220001916b (Nordic TX) (all) (pres) (RX) 2026-12-07T14:13:54 1027.63 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16bf22000003b7 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:13:54 9.51°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16c04e00001c6a (Nordic TX) (all) (humi) (RX) 2026-12-07T14:18:54 72.74%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16c04e00019167 (Nordic TX) (all) (pres) (RX) 2026-12-07T14:18:54 1027.59 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16c04e000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:18:54 9.52°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16c17b00001c6b (Nordic TX) (all) (humi) (RX) 2026-12-07T14:23:55 72.75%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16c17b00019175 (Nordic TX) (all) (pres) (RX) 2026-12-07T14:23:55 1027.73 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16c17b000003b7 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:23:55 9.51°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16c2a800001c62 (Nordic TX) (all) (humi) (RX) 2026-12-07T14:28:56 72.66%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16c2a800019180 (Nordic TX) (all) (pres) (RX) 2026-12-07T14:28:56 1027.84 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16c2a8000003b7 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:28:56 9.51°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16c3d400001c59 (Nordic TX) (all) (humi) (RX) 2026-12-07T14:33:56 72.57%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16c3d40001917e (Nordic TX) (all) (pres) (RX) 2026-12-07T14:33:56 1027.82 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16c3d4000003b6 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:33:56 9.50°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16c50100001c66 (Nordic TX) (all) (humi) (RX) 2026-12-07T14:38:57 72.70%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16c50100019175 (Nordic TX) (all) (pres) (RX) 2026-12-07T14:38:57 1027.73 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16c501000003b4 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:38:57 9.48°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16c62e00001c62 (Nordic TX) (all) (humi) (RX) 2026-12-07T14:43:58 72.66%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16c62e00019171 (Nordic TX) (all) (pres) (RX) 2026-12-07T14:43:58 1027.69 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16c62e000003b5 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:43:58 9.49°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16c75b00001c65 (Nordic TX) (all) (humi) (RX) 2026-12-07T14:48:59 72.69%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16c75b00019179 (Nordic TX) (all) (pres) (RX) 2026-12-07T14:48:59 1027.77 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16c75b000003b3 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:48:59 9.47°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16c88700001c78 (Nordic TX) (all) (humi) (RX) 2026-12-07T14:53:59 72.88%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16c88700019187 (Nordic TX) (all) (pres) (RX) 2026-12-07T14:53:59 1027.91 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16c887000003b2 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:53:59 9.46°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16c9b400001c87 (Nordic TX) (all) (humi) (RX) 2026-12-07T14:59:00 73.03%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16c9b400019188 (Nordic TX) (all) (pres) (RX) 2026-12-07T14:59:00 1027.92 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16c9b4000003b0 (Nordic TX) (all) (temp) (RX) 2026-12-07T14:59:00 9.44°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16cae100001c94 (Nordic TX) (all) (humi) (RX) 2026-12-07T15:04:01 73.16%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16cae10001919b (Nordic TX) (all) (pres) (RX) 2026-12-07T15:04:01 1028.11 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16cae1000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T15:04:01 9.41°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16cc0d00001c99 (Nordic TX) (all) (humi) (RX) 2026-12-07T15:09:01 73.21%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16cc0d0001919d (Nordic TX) (all) (pres) (RX) 2026-12-07T15:09:01 1028.13 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16cc0d000003ad (Nordic TX) (all) (temp) (RX) 2026-12-07T15:09:01 9.41°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16cd3a00001c9c (Nordic TX) (all) (humi) (RX) 2026-12-07T15:14:02 73.24%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16cd3a0001919d (Nordic TX) (all) (pres) (RX) 2026-12-07T15:14:02 1028.13 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16cd3a000003aa (Nordic TX) (all) (temp) (RX) 2026-12-07T15:14:02 9.38°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ce6700001ca5 (Nordic TX) (all) (humi) (RX) 2026-12-07T15:19:03 73.33%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ce67000191ae (Nordic TX) (all) (pres) (RX) 2026-12-07T15:19:03 1028.30 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ce67000003a8 (Nordic TX) (all) (temp) (RX) 2026-12-07T15:19:03 9.36°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16cf9300001cb0 (Nordic TX) (all) (humi) (RX) 2026-12-07T15:24:03 73.44%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16cf93000191b2 (Nordic TX) (all) (pres) (RX) 2026-12-07T15:24:03 1028.34 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16cf93000003a7 (Nordic TX) (all) (temp) (RX) 2026-12-07T15:24:03 9.35°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16d0c000001cb8 (Nordic TX) (all) (humi) (RX) 2026-12-07T15:29:04 73.52%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16d0c0000191aa (Nordic TX) (all) (pres) (RX) 2026-12-07T15:29:04 1028.26 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16d0c0000003a7 (Nordic TX) (all) (temp) (RX) 2026-12-07T15:29:04 9.35°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16d1ed00001cdf (Nordic TX) (all) (humi) (RX) 2026-12-07T15:34:05 73.91%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16d1ed000191b9 (Nordic TX) (all) (pres) (RX) 2026-12-07T15:34:05 1028.41 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16d1ed000003a5 (Nordic TX) (all) (temp) (RX) 2026-12-07T15:34:05 9.33°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16d31900001d10 (Nordic TX) (all) (humi) (RX) 2026-12-07T15:39:05 74.40%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16d319000191b7 (Nordic TX) (all) (pres) (RX) 2026-12-07T15:39:05 1028.39 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16d3190000039c (Nordic TX) (all) (temp) (RX) 2026-12-07T15:39:05 9.24°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16d44600001d2f (Nordic TX) (all) (humi) (RX) 2026-12-07T15:44:06 74.71%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16d446000191bb (Nordic TX) (all) (pres) (RX) 2026-12-07T15:44:06 1028.43 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16d44600000397 (Nordic TX) (all) (temp) (RX) 2026-12-07T15:44:06 9.19°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16d57300001d4d (Nordic TX) (all) (humi) (RX) 2026-12-07T15:49:07 75.01%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16d573000191bd (Nordic TX) (all) (pres) (RX) 2026-12-07T15:49:07 1028.45 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16d57300000394 (Nordic TX) (all) (temp) (RX) 2026-12-07T15:49:07 9.16°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16d6a000001d57 (Nordic TX) (all) (humi) (RX) 2026-12-07T15:54:08 75.11%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16d6a0000191cb (Nordic TX) (all) (pres) (RX) 2026-12-07T15:54:08 1028.59 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16d6a000000390 (Nordic TX) (all) (temp) (RX) 2026-12-07T15:54:08 9.12°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16d7cc00001d54 (Nordic TX) (all) (humi) (RX) 2026-12-07T15:59:08 75.08%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16d7cc000191cd (Nordic TX) (all) (pres) (RX) 2026-12-07T15:59:08 1028.61 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16d7cc00000391 (Nordic TX) (all) (temp) (RX) 2026-12-07T15:59:08 9.13°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16d8f900001d4c (Nordic TX) (all) (humi) (RX) 2026-12-07T16:04:09 75.00%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16d8f9000191d1 (Nordic TX) (all) (pres) (RX) 2026-12-07T16:04:09 1028.65 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16d8f900000394 (Nordic TX) (all) (temp) (RX) 2026-12-07T16:04:09 9.16°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16da2600001d36 (Nordic TX) (all) (humi) (RX) 2026-12-07T16:09:10 74.78%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16da26000191de (Nordic TX) (all) (pres) (RX) 2026-12-07T16:09:10 1028.78 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16da2600000399 (Nordic TX) (all) (temp) (RX) 2026-12-07T16:09:10 9.21°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16db5200001d26 (Nordic TX) (all) (humi) (RX) 2026-12-07T16:14:10 74.62%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16db52000191de (Nordic TX) (all) (pres) (RX) 2026-12-07T16:14:10 1028.78 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16db520000039f (Nordic TX) (all) (temp) (RX) 2026-12-07T16:14:10 9.27°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16dc7f00001d26 (Nordic TX) (all) (humi) (RX) 2026-12-07T16:19:11 74.62%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16dc7f000191e8 (Nordic TX) (all) (pres) (RX) 2026-12-07T16:19:11 1028.88 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16dc7f000003a5 (Nordic TX) (all) (temp) (RX) 2026-12-07T16:19:11 9.33°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ddac00001d1e (Nordic TX) (all) (humi) (RX) 2026-12-07T16:24:12 74.54%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ddac000191e9 (Nordic TX) (all) (pres) (RX) 2026-12-07T16:24:12 1028.89 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ddac000003ab (Nordic TX) (all) (temp) (RX) 2026-12-07T16:24:12 9.39°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ded800001d17 (Nordic TX) (all) (humi) (RX) 2026-12-07T16:29:12 74.47%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ded8000191e2 (Nordic TX) (all) (pres) (RX) 2026-12-07T16:29:12 1028.82 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ded8000003b3 (Nordic TX) (all) (temp) (RX) 2026-12-07T16:29:12 9.47°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16e00500001d15 (Nordic TX) (all) (humi) (RX) 2026-12-07T16:34:13 74.45%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16e005000191e4 (Nordic TX) (all) (pres) (RX) 2026-12-07T16:34:13 1028.84 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16e005000003bb (Nordic TX) (all) (temp) (RX) 2026-12-07T16:34:13 9.55°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16e13200001d04 (Nordic TX) (all) (humi) (RX) 2026-12-07T16:39:14 74.28%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16e132000191df (Nordic TX) (all) (pres) (RX) 2026-12-07T16:39:14 1028.79 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16e132000003c4 (Nordic TX) (all) (temp) (RX) 2026-12-07T16:39:14 9.64°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16e25e00001cf7 (Nordic TX) (all) (humi) (RX) 2026-12-07T16:44:14 74.15%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16e25e000191de (Nordic TX) (all) (pres) (RX) 2026-12-07T16:44:14 1028.78 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16e25e000003cd (Nordic TX) (all) (temp) (RX) 2026-12-07T16:44:14 9.73°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16e38b00001ce8 (Nordic TX) (all) (humi) (RX) 2026-12-07T16:49:15 74.00%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16e38b000191e3 (Nordic TX) (all) (pres) (RX) 2026-12-07T16:49:15 1028.83 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16e38b000003d8 (Nordic TX) (all) (temp) (RX) 2026-12-07T16:49:15 9.84°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16e4b800001ccf (Nordic TX) (all) (humi) (RX) 2026-12-07T16:54:16 73.75%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16e4b8000191d5 (Nordic TX) (all) (pres) (RX) 2026-12-07T16:54:16 1028.69 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16e4b8000003e4 (Nordic TX) (all) (temp) (RX) 2026-12-07T16:54:16 9.96°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16e5e500001cbb (Nordic TX) (all) (humi) (RX) 2026-12-07T16:59:17 73.55%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16e5e5000191de (Nordic TX) (all) (pres) (RX) 2026-12-07T16:59:17 1028.78 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16e5e5000003f1 (Nordic TX) (all) (temp) (RX) 2026-12-07T16:59:17 10.09°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16e71100001ca9 (Nordic TX) (all) (humi) (RX) 2026-12-07T17:04:17 73.37%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16e711000191da (Nordic TX) (all) (pres) (RX) 2026-12-07T17:04:17 1028.74 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16e711000003f5 (Nordic TX) (all) (temp) (RX) 2026-12-07T17:04:17 10.13°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16e83e00001c98 (Nordic TX) (all) (humi) (RX) 2026-12-07T17:09:18 73.20%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16e83e000191df (Nordic TX) (all) (pres) (RX) 2026-12-07T17:09:18 1028.79 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16e83e000003f8 (Nordic TX) (all) (temp) (RX) 2026-12-07T17:09:18 10.16°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16e96b00001c95 (Nordic TX) (all) (humi) (RX) 2026-12-07T17:14:19 73.17%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16e96b000191e8 (Nordic TX) (all) (pres) (RX) 2026-12-07T17:14:19 1028.88 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16e96b000003f8 (Nordic TX) (all) (temp) (RX) 2026-12-07T17:14:19 10.16°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ea9700001c96 (Nordic TX) (all) (humi) (RX) 2026-12-07T17:19:19 73.18%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ea97000191ef (Nordic TX) (all) (pres) (RX) 2026-12-07T17:19:19 1028.95 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ea97000003f9 (Nordic TX) (all) (temp) (RX) 2026-12-07T17:19:19 10.17°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ebc400001c94 (Nordic TX) (all) (humi) (RX) 2026-12-07T17:24:20 73.16%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ebc4000191fb (Nordic TX) (all) (pres) (RX) 2026-12-07T17:24:20 1029.07 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ebc4000003f8 (Nordic TX) (all) (temp) (RX) 2026-12-07T17:24:20 10.16°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ecf100001c9c (Nordic TX) (all) (humi) (RX) 2026-12-07T17:29:21 73.24%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ecf100019204 (Nordic TX) (all) (pres) (RX) 2026-12-07T17:29:21 1029.16 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ecf1000003ff (Nordic TX) (all) (temp) (RX) 2026-12-07T17:29:21 10.23°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ee1d00001c8f (Nordic TX) (all) (humi) (RX) 2026-12-07T17:34:21 73.11%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ee1d000191f9 (Nordic TX) (all) (pres) (RX) 2026-12-07T17:34:21 1029.05 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ee1d0000040a (Nordic TX) (all) (temp) (RX) 2026-12-07T17:34:21 10.34°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ef4a00001c79 (Nordic TX) (all) (humi) (RX) 2026-12-07T17:39:22 72.89%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ef4a00019205 (Nordic TX) (all) (pres) (RX) 2026-12-07T17:39:22 1029.17 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ef4a00000413 (Nordic TX) (all) (temp) (RX) 2026-12-07T17:39:22 10.43°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16f07700001c7a (Nordic TX) (all) (humi) (RX) 2026-12-07T17:44:23 72.90%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16f0770001920a (Nordic TX) (all) (pres) (RX) 2026-12-07T17:44:23 1029.22 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16f0770000041a (Nordic TX) (all) (temp) (RX) 2026-12-07T17:44:23 10.50°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16f1a300001c70 (Nordic TX) (all) (humi) (RX) 2026-12-07T17:49:23 72.80%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16f1a30001920d (Nordic TX) (all) (pres) (RX) 2026-12-07T17:49:23 1029.25 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16f1a30000041f (Nordic TX) (all) (temp) (RX) 2026-12-07T17:49:23 10.55°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16f2d000001c5d (Nordic TX) (all) (humi) (RX) 2026-12-07T17:54:24 72.61%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16f2d00001920b (Nordic TX) (all) (pres) (RX) 2026-12-07T17:54:24 1029.23 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16f2d000000427 (Nordic TX) (all) (temp) (RX) 2026-12-07T17:54:24 10.63°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16f3fd00001c4d (Nordic TX) (all) (humi) (RX) 2026-12-07T17:59:25 72.45%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16f3fd00019205 (Nordic TX) (all) (pres) (RX) 2026-12-07T17:59:25 1029.17 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16f3fd0000042c (Nordic TX) (all) (temp) (RX) 2026-12-07T17:59:25 10.68°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16f52a00001c42 (Nordic TX) (all) (humi) (RX) 2026-12-07T18:04:26 72.34%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16f52a00019206 (Nordic TX) (all) (pres) (RX) 2026-12-07T18:04:26 1029.18 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16f52a0000042c (Nordic TX) (all) (temp) (RX) 2026-12-07T18:04:26 10.68°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16f65600001c42 (Nordic TX) (all) (humi) (RX) 2026-12-07T18:09:26 72.34%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16f65600019201 (Nordic TX) (all) (pres) (RX) 2026-12-07T18:09:26 1029.13 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16f6560000042b (Nordic TX) (all) (temp) (RX) 2026-12-07T18:09:26 10.67°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16f78300001c44 (Nordic TX) (all) (humi) (RX) 2026-12-07T18:14:27 72.36%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16f783000191fc (Nordic TX) (all) (pres) (RX) 2026-12-07T18:14:27 1029.08 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16f7830000042f (Nordic TX) (all) (temp) (RX) 2026-12-07T18:14:27 10.71°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16f8b000001c2f (Nordic TX) (all) (humi) (RX) 2026-12-07T18:19:28 72.15%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16f8b0000191f8 (Nordic TX) (all) (pres) (RX) 2026-12-07T18:19:28 1029.04 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16f8b000000438 (Nordic TX) (all) (temp) (RX) 2026-12-07T18:19:28 10.80°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16f9dc00001c2d (Nordic TX) (all) (humi) (RX) 2026-12-07T18:24:28 72.13%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16f9dc000191f0 (Nordic TX) (all) (pres) (RX) 2026-12-07T18:24:28 1028.96 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16f9dc00000446 (Nordic TX) (all) (temp) (RX) 2026-12-07T18:24:28 10.94°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16fb0900001c04 (Nordic TX) (all) (humi) (RX) 2026-12-07T18:29:29 71.72%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16fb09000191f6 (Nordic TX) (all) (pres) (RX) 2026-12-07T18:29:29 1029.02 hPa
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16fb0900000452 (Nordic TX) (all) (temp) (RX) 2026-12-07T18:29:29 11.06°C
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16fc3600001be1 (Nordic TX) (all) (humi) (RX) 2026-12-07T18:34:30 71.37%
[2026-12-07T15:26:40] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16fc36000191f2 (Nordic TX) (all) (pres) (RX) 2026-12-07T18:34:30 1028.98 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16fc360000045e (Nordic TX) (all) (temp) (RX) 2026-12-07T18:34:30 11.18°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16fd6200001bcd (Nordic TX) (all) (humi) (RX) 2026-12-07T18:39:30 71.17%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16fd62000191fb (Nordic TX) (all) (pres) (RX) 2026-12-07T18:39:30 1029.07 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16fd6200000465 (Nordic TX) (all) (temp) (RX) 2026-12-07T18:39:30 11.25°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16fe8f00001bbc (Nordic TX) (all) (humi) (RX) 2026-12-07T18:44:31 71.00%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16fe8f000191f2 (Nordic TX) (all) (pres) (RX) 2026-12-07T18:44:31 1028.98 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16fe8f0000046f (Nordic TX) (all) (temp) (RX) 2026-12-07T18:44:31 11.35°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b16ffbc00001ba5 (Nordic TX) (all) (humi) (RX) 2026-12-07T18:49:32 70.77%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b16ffbc000191fa (Nordic TX) (all) (pres) (RX) 2026-12-07T18:49:32 1029.06 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b16ffbc00000471 (Nordic TX) (all) (temp) (RX) 2026-12-07T18:49:32 11.37°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1700e800001ba7 (Nordic TX) (all) (humi) (RX) 2026-12-07T18:54:32 70.79%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1700e8000191f0 (Nordic TX) (all) (pres) (RX) 2026-12-07T18:54:32 1028.96 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1700e800000479 (Nordic TX) (all) (temp) (RX) 2026-12-07T18:54:32 11.45°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17021500001b8e (Nordic TX) (all) (humi) (RX) 2026-12-07T18:59:33 70.54%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b170215000191ed (Nordic TX) (all) (pres) (RX) 2026-12-07T18:59:33 1028.93 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17021500000486 (Nordic TX) (all) (temp) (RX) 2026-12-07T18:59:33 11.58°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17034200001b6d (Nordic TX) (all) (humi) (RX) 2026-12-07T19:04:34 70.21%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b170342000191eb (Nordic TX) (all) (pres) (RX) 2026-12-07T19:04:34 1028.91 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1703420000048e (Nordic TX) (all) (temp) (RX) 2026-12-07T19:04:34 11.66°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17046e00001b6a (Nordic TX) (all) (humi) (RX) 2026-12-07T19:09:34 70.18%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17046e000191db (Nordic TX) (all) (pres) (RX) 2026-12-07T19:09:34 1028.75 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17046e0000048f (Nordic TX) (all) (temp) (RX) 2026-12-07T19:09:34 11.67°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17059b00001b6c (Nordic TX) (all) (humi) (RX) 2026-12-07T19:14:35 70.20%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17059b000191cf (Nordic TX) (all) (pres) (RX) 2026-12-07T19:14:35 1028.63 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17059b0000048c (Nordic TX) (all) (temp) (RX) 2026-12-07T19:14:35 11.64°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1706c800001b91 (Nordic TX) (all) (humi) (RX) 2026-12-07T19:19:36 70.57%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1706c8000191ca (Nordic TX) (all) (pres) (RX) 2026-12-07T19:19:36 1028.58 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1706c80000048e (Nordic TX) (all) (temp) (RX) 2026-12-07T19:19:36 11.66°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1707f500001b71 (Nordic TX) (all) (humi) (RX) 2026-12-07T19:24:37 70.25%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1707f5000191c9 (Nordic TX) (all) (pres) (RX) 2026-12-07T19:24:37 1028.57 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1707f500000494 (Nordic TX) (all) (temp) (RX) 2026-12-07T19:24:37 11.72°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17092100001b60 (Nordic TX) (all) (humi) (RX) 2026-12-07T19:29:37 70.08%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b170921000191ba (Nordic TX) (all) (pres) (RX) 2026-12-07T19:29:37 1028.42 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b170921000004aa (Nordic TX) (all) (temp) (RX) 2026-12-07T19:29:37 11.94°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b170a4e00001b20 (Nordic TX) (all) (humi) (RX) 2026-12-07T19:34:38 69.44%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b170a4e000191c1 (Nordic TX) (all) (pres) (RX) 2026-12-07T19:34:38 1028.49 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b170a4e000004c1 (Nordic TX) (all) (temp) (RX) 2026-12-07T19:34:38 12.17°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b170b7b00001af8 (Nordic TX) (all) (humi) (RX) 2026-12-07T19:39:39 69.04%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b170b7b000191b6 (Nordic TX) (all) (pres) (RX) 2026-12-07T19:39:39 1028.38 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b170b7b000004cc (Nordic TX) (all) (temp) (RX) 2026-12-07T19:39:39 12.28°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b170ca700001adf (Nordic TX) (all) (humi) (RX) 2026-12-07T19:44:39 68.79%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b170ca7000191b6 (Nordic TX) (all) (pres) (RX) 2026-12-07T19:44:39 1028.38 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b170ca7000004dd (Nordic TX) (all) (temp) (RX) 2026-12-07T19:44:39 12.45°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b170dd400001aba (Nordic TX) (all) (humi) (RX) 2026-12-07T19:49:40 68.42%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b170dd4000191b7 (Nordic TX) (all) (pres) (RX) 2026-12-07T19:49:40 1028.39 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b170dd4000004e1 (Nordic TX) (all) (temp) (RX) 2026-12-07T19:49:40 12.49°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b170f0100001aba (Nordic TX) (all) (humi) (RX) 2026-12-07T19:54:41 68.42%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b170f01000191b4 (Nordic TX) (all) (pres) (RX) 2026-12-07T19:54:41 1028.36 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b170f01000004db (Nordic TX) (all) (temp) (RX) 2026-12-07T19:54:41 12.43°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17102d00001aca (Nordic TX) (all) (humi) (RX) 2026-12-07T19:59:41 68.58%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17102d000191ad (Nordic TX) (all) (pres) (RX) 2026-12-07T19:59:41 1028.29 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17102d000004d9 (Nordic TX) (all) (temp) (RX) 2026-12-07T19:59:41 12.41°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17115a00001ab2 (Nordic TX) (all) (humi) (RX) 2026-12-07T20:04:42 68.34%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17115a000191c1 (Nordic TX) (all) (pres) (RX) 2026-12-07T20:04:42 1028.49 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17115a000004e3 (Nordic TX) (all) (temp) (RX) 2026-12-07T20:04:42 12.51°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17128700001a9d (Nordic TX) (all) (humi) (RX) 2026-12-07T20:09:43 68.13%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b171287000191c7 (Nordic TX) (all) (pres) (RX) 2026-12-07T20:09:43 1028.55 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b171287000004e4 (Nordic TX) (all) (temp) (RX) 2026-12-07T20:09:43 12.52°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1713b300001a9e (Nordic TX) (all) (humi) (RX) 2026-12-07T20:14:43 68.14%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1713b3000191b3 (Nordic TX) (all) (pres) (RX) 2026-12-07T20:14:43 1028.35 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1713b3000004e1 (Nordic TX) (all) (temp) (RX) 2026-12-07T20:14:43 12.49°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1714e000001a9a (Nordic TX) (all) (humi) (RX) 2026-12-07T20:19:44 68.10%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1714e0000191b1 (Nordic TX) (all) (pres) (RX) 2026-12-07T20:19:44 1028.33 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1714e0000004ea (Nordic TX) (all) (temp) (RX) 2026-12-07T20:19:44 12.58°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17160d00001a67 (Nordic TX) (all) (humi) (RX) 2026-12-07T20:24:45 67.59%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17160d000191af (Nordic TX) (all) (pres) (RX) 2026-12-07T20:24:45 1028.31 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17160d000004fc (Nordic TX) (all) (temp) (RX) 2026-12-07T20:24:45 12.76°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17173a00001a50 (Nordic TX) (all) (humi) (RX) 2026-12-07T20:29:46 67.36%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17173a000191af (Nordic TX) (all) (pres) (RX) 2026-12-07T20:29:46 1028.31 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17173a00000505 (Nordic TX) (all) (temp) (RX) 2026-12-07T20:29:46 12.85°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17186600001a55 (Nordic TX) (all) (humi) (RX) 2026-12-07T20:34:46 67.41%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b171866000191a7 (Nordic TX) (all) (pres) (RX) 2026-12-07T20:34:46 1028.23 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17186600000504 (Nordic TX) (all) (temp) (RX) 2026-12-07T20:34:46 12.84°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17199300001a49 (Nordic TX) (all) (humi) (RX) 2026-12-07T20:39:47 67.29%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1719930001919b (Nordic TX) (all) (pres) (RX) 2026-12-07T20:39:47 1028.11 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17199300000505 (Nordic TX) (all) (temp) (RX) 2026-12-07T20:39:47 12.85°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b171ac000001a52 (Nordic TX) (all) (humi) (RX) 2026-12-07T20:44:48 67.38%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b171ac000019195 (Nordic TX) (all) (pres) (RX) 2026-12-07T20:44:48 1028.05 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b171ac0000004fd (Nordic TX) (all) (temp) (RX) 2026-12-07T20:44:48 12.77°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b171bec00001a68 (Nordic TX) (all) (humi) (RX) 2026-12-07T20:49:48 67.60%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b171bec0001918f (Nordic TX) (all) (pres) (RX) 2026-12-07T20:49:48 1027.99 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b171bec000004f7 (Nordic TX) (all) (temp) (RX) 2026-12-07T20:49:48 12.71°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b171d1900001a76 (Nordic TX) (all) (humi) (RX) 2026-12-07T20:54:49 67.74%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b171d190001917d (Nordic TX) (all) (pres) (RX) 2026-12-07T20:54:49 1027.81 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b171d19000004ea (Nordic TX) (all) (temp) (RX) 2026-12-07T20:54:49 12.58°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11620d00001e4c (Nordic TX) (all) (humi) (RX) 2026-12-03T12:35:25 77.56%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11620d000189a6 (Nordic TX) (all) (pres) (RX) 2026-12-03T12:35:25 1007.74 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11620d00000322 (Nordic TX) (all) (temp) (RX) 2026-12-03T12:35:25 8.02°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11633a00001e54 (Nordic TX) (all) (humi) (RX) 2026-12-03T12:40:26 77.64%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11633a000189a5 (Nordic TX) (all) (pres) (RX) 2026-12-03T12:40:26 1007.73 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11633a00000322 (Nordic TX) (all) (temp) (RX) 2026-12-03T12:40:26 8.02°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11646600001e62 (Nordic TX) (all) (humi) (RX) 2026-12-03T12:45:26 77.78%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b116466000189a5 (Nordic TX) (all) (pres) (RX) 2026-12-03T12:45:26 1007.73 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11646600000322 (Nordic TX) (all) (temp) (RX) 2026-12-03T12:45:26 8.02°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11659300001e61 (Nordic TX) (all) (humi) (RX) 2026-12-03T12:50:27 77.77%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b116593000189a6 (Nordic TX) (all) (pres) (RX) 2026-12-03T12:50:27 1007.74 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11659300000324 (Nordic TX) (all) (temp) (RX) 2026-12-03T12:50:27 8.04°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1166c000001e70 (Nordic TX) (all) (humi) (RX) 2026-12-03T12:55:28 77.92%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1166c0000189a4 (Nordic TX) (all) (pres) (RX) 2026-12-03T12:55:28 1007.72 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1166c000000323 (Nordic TX) (all) (temp) (RX) 2026-12-03T12:55:28 8.03°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1167ec00001e7d (Nordic TX) (all) (humi) (RX) 2026-12-03T13:00:28 78.05%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1167ec0001899e (Nordic TX) (all) (pres) (RX) 2026-12-03T13:00:28 1007.66 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1167ec00000323 (Nordic TX) (all) (temp) (RX) 2026-12-03T13:00:28 8.03°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11691900001e7d (Nordic TX) (all) (humi) (RX) 2026-12-03T13:05:29 78.05%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b116919000189a6 (Nordic TX) (all) (pres) (RX) 2026-12-03T13:05:29 1007.74 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11691900000324 (Nordic TX) (all) (temp) (RX) 2026-12-03T13:05:29 8.04°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b116a4600001e81 (Nordic TX) (all) (humi) (RX) 2026-12-03T13:10:30 78.09%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b116a46000189a9 (Nordic TX) (all) (pres) (RX) 2026-12-03T13:10:30 1007.77 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b116a4600000320 (Nordic TX) (all) (temp) (RX) 2026-12-03T13:10:30 8.00°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b116b7200001e85 (Nordic TX) (all) (humi) (RX) 2026-12-03T13:15:30 78.13%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b116b72000189a8 (Nordic TX) (all) (pres) (RX) 2026-12-03T13:15:30 1007.76 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b116b720000031e (Nordic TX) (all) (temp) (RX) 2026-12-03T13:15:30 7.98°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b116c9f00001e97 (Nordic TX) (all) (humi) (RX) 2026-12-03T13:20:31 78.31%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b116c9f000189b5 (Nordic TX) (all) (pres) (RX) 2026-12-03T13:20:31 1007.89 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b116c9f0000031d (Nordic TX) (all) (temp) (RX) 2026-12-03T13:20:31 7.97°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b116dcc00001e93 (Nordic TX) (all) (humi) (RX) 2026-12-03T13:25:32 78.27%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b116dcc000189b5 (Nordic TX) (all) (pres) (RX) 2026-12-03T13:25:32 1007.89 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b116dcc0000031d (Nordic TX) (all) (temp) (RX) 2026-12-03T13:25:32 7.97°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b116ef900001ea4 (Nordic TX) (all) (humi) (RX) 2026-12-03T13:30:33 78.44%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b116ef9000189ba (Nordic TX) (all) (pres) (RX) 2026-12-03T13:30:33 1007.94 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b116ef90000031b (Nordic TX) (all) (temp) (RX) 2026-12-03T13:30:33 7.95°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11702500001e9f (Nordic TX) (all) (humi) (RX) 2026-12-03T13:35:33 78.39%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b117025000189b4 (Nordic TX) (all) (pres) (RX) 2026-12-03T13:35:33 1007.88 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11702500000317 (Nordic TX) (all) (temp) (RX) 2026-12-03T13:35:33 7.91°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11715200001ea2 (Nordic TX) (all) (humi) (RX) 2026-12-03T13:40:34 78.42%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b117152000189ba (Nordic TX) (all) (pres) (RX) 2026-12-03T13:40:34 1007.94 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11715200000318 (Nordic TX) (all) (temp) (RX) 2026-12-03T13:40:34 7.92°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11727f00001ead (Nordic TX) (all) (humi) (RX) 2026-12-03T13:45:35 78.53%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11727f000189b4 (Nordic TX) (all) (pres) (RX) 2026-12-03T13:45:35 1007.88 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11727f00000314 (Nordic TX) (all) (temp) (RX) 2026-12-03T13:45:35 7.88°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1173ab00001eb1 (Nordic TX) (all) (humi) (RX) 2026-12-03T13:50:35 78.57%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1173ab000189ba (Nordic TX) (all) (pres) (RX) 2026-12-03T13:50:35 1007.94 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1173ab00000310 (Nordic TX) (all) (temp) (RX) 2026-12-03T13:50:35 7.84°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1174d800001eb3 (Nordic TX) (all) (humi) (RX) 2026-12-03T13:55:36 78.59%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1174d8000189b6 (Nordic TX) (all) (pres) (RX) 2026-12-03T13:55:36 1007.90 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1174d80000030f (Nordic TX) (all) (temp) (RX) 2026-12-03T13:55:36 7.83°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11760500001ec4 (Nordic TX) (all) (humi) (RX) 2026-12-03T14:00:37 78.76%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b117605000189b8 (Nordic TX) (all) (pres) (RX) 2026-12-03T14:00:37 1007.92 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1176050000030b (Nordic TX) (all) (temp) (RX) 2026-12-03T14:00:37 7.79°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11773100001ec8 (Nordic TX) (all) (humi) (RX) 2026-12-03T14:05:37 78.80%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b117731000189b6 (Nordic TX) (all) (pres) (RX) 2026-12-03T14:05:37 1007.90 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1177310000030c (Nordic TX) (all) (temp) (RX) 2026-12-03T14:05:37 7.80°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11785e00001ecc (Nordic TX) (all) (humi) (RX) 2026-12-03T14:10:38 78.84%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11785e000189b4 (Nordic TX) (all) (pres) (RX) 2026-12-03T14:10:38 1007.88 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11785e0000030c (Nordic TX) (all) (temp) (RX) 2026-12-03T14:10:38 7.80°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11798b00001edf (Nordic TX) (all) (humi) (RX) 2026-12-03T14:15:39 79.03%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11798b000189b4 (Nordic TX) (all) (pres) (RX) 2026-12-03T14:15:39 1007.88 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11798b0000030b (Nordic TX) (all) (temp) (RX) 2026-12-03T14:15:39 7.79°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b117ab700001ee5 (Nordic TX) (all) (humi) (RX) 2026-12-03T14:20:39 79.09%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b117ab7000189ae (Nordic TX) (all) (pres) (RX) 2026-12-03T14:20:39 1007.82 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b117ab70000030c (Nordic TX) (all) (temp) (RX) 2026-12-03T14:20:39 7.80°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b117be400001ef0 (Nordic TX) (all) (humi) (RX) 2026-12-03T14:25:40 79.20%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b117be4000189b2 (Nordic TX) (all) (pres) (RX) 2026-12-03T14:25:40 1007.86 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b117be40000030d (Nordic TX) (all) (temp) (RX) 2026-12-03T14:25:40 7.81°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b117d1100001ef6 (Nordic TX) (all) (humi) (RX) 2026-12-03T14:30:41 79.26%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b117d11000189b4 (Nordic TX) (all) (pres) (RX) 2026-12-03T14:30:41 1007.88 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b117d110000030f (Nordic TX) (all) (temp) (RX) 2026-12-03T14:30:41 7.83°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b117e3e00001ef5 (Nordic TX) (all) (humi) (RX) 2026-12-03T14:35:42 79.25%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b117e3e000189ae (Nordic TX) (all) (pres) (RX) 2026-12-03T14:35:42 1007.82 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b117e3e00000310 (Nordic TX) (all) (temp) (RX) 2026-12-03T14:35:42 7.84°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b117f6a00001efd (Nordic TX) (all) (humi) (RX) 2026-12-03T14:40:42 79.33%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b117f6a000189b7 (Nordic TX) (all) (pres) (RX) 2026-12-03T14:40:42 1007.91 hPa
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b117f6a00000311 (Nordic TX) (all) (temp) (RX) 2026-12-03T14:40:42 7.85°C
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11809700001f06 (Nordic TX) (all) (humi) (RX) 2026-12-03T14:45:43 79.42%
[2026-12-07T15:26:41] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b118097000189b0 (Nordic TX) (all) (pres) (RX) 2026-12-03T14:45:43 1007.84 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11809700000310 (Nordic TX) (all) (temp) (RX) 2026-12-03T14:45:43 7.84°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1181c400001f05 (Nordic TX) (all) (humi) (RX) 2026-12-03T14:50:44 79.41%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1181c4000189b4 (Nordic TX) (all) (pres) (RX) 2026-12-03T14:50:44 1007.88 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1181c400000314 (Nordic TX) (all) (temp) (RX) 2026-12-03T14:50:44 7.88°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1182f000001f06 (Nordic TX) (all) (humi) (RX) 2026-12-03T14:55:44 79.42%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1182f0000189af (Nordic TX) (all) (pres) (RX) 2026-12-03T14:55:44 1007.83 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1182f000000314 (Nordic TX) (all) (temp) (RX) 2026-12-03T14:55:44 7.88°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11841d00001f14 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:00:45 79.56%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11841d000189a3 (Nordic TX) (all) (pres) (RX) 2026-12-03T15:00:45 1007.71 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11841d00000316 (Nordic TX) (all) (temp) (RX) 2026-12-03T15:00:45 7.90°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11854a00001f17 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:05:46 79.59%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11854a000189b4 (Nordic TX) (all) (pres) (RX) 2026-12-03T15:05:46 1007.88 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11854a00000315 (Nordic TX) (all) (temp) (RX) 2026-12-03T15:05:46 7.89°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11867600001f15 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:10:46 79.57%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b118676000189b4 (Nordic TX) (all) (pres) (RX) 2026-12-03T15:10:46 1007.88 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11867600000317 (Nordic TX) (all) (temp) (RX) 2026-12-03T15:10:46 7.91°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1187a300001f20 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:15:47 79.68%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1187a3000189bd (Nordic TX) (all) (pres) (RX) 2026-12-03T15:15:47 1007.97 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1187a300000318 (Nordic TX) (all) (temp) (RX) 2026-12-03T15:15:47 7.92°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1188d000001f26 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:20:48 79.74%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1188d0000189c1 (Nordic TX) (all) (pres) (RX) 2026-12-03T15:20:48 1008.01 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1188d00000031b (Nordic TX) (all) (temp) (RX) 2026-12-03T15:20:48 7.95°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1189fc00001f27 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:25:48 79.75%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1189fc000189c4 (Nordic TX) (all) (pres) (RX) 2026-12-03T15:25:48 1008.04 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1189fc0000031b (Nordic TX) (all) (temp) (RX) 2026-12-03T15:25:48 7.95°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b118b2900001f2f (Nordic TX) (all) (humi) (RX) 2026-12-03T15:30:49 79.83%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b118b29000189ca (Nordic TX) (all) (pres) (RX) 2026-12-03T15:30:49 1008.10 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b118b290000031b (Nordic TX) (all) (temp) (RX) 2026-12-03T15:30:49 7.95°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b118c5600001f34 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:35:50 79.88%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b118c56000189c8 (Nordic TX) (all) (pres) (RX) 2026-12-03T15:35:50 1008.08 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b118c560000031c (Nordic TX) (all) (temp) (RX) 2026-12-03T15:35:50 7.96°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b118d8300001f37 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:40:51 79.91%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b118d83000189d0 (Nordic TX) (all) (pres) (RX) 2026-12-03T15:40:51 1008.16 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b118d830000031b (Nordic TX) (all) (temp) (RX) 2026-12-03T15:40:51 7.95°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b118eaf00001f3f (Nordic TX) (all) (humi) (RX) 2026-12-03T15:45:51 79.99%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b118eaf000189cf (Nordic TX) (all) (pres) (RX) 2026-12-03T15:45:51 1008.15 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b118eaf0000031a (Nordic TX) (all) (temp) (RX) 2026-12-03T15:45:51 7.94°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b118fdc00001f42 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:50:52 80.02%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b118fdc000189e1 (Nordic TX) (all) (pres) (RX) 2026-12-03T15:50:52 1008.33 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b118fdc0000031b (Nordic TX) (all) (temp) (RX) 2026-12-03T15:50:52 7.95°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11910900001f44 (Nordic TX) (all) (humi) (RX) 2026-12-03T15:55:53 80.04%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b119109000189e5 (Nordic TX) (all) (pres) (RX) 2026-12-03T15:55:53 1008.37 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1191090000031c (Nordic TX) (all) (temp) (RX) 2026-12-03T15:55:53 7.96°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11923500001f4c (Nordic TX) (all) (humi) (RX) 2026-12-03T16:00:53 80.12%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b119235000189e2 (Nordic TX) (all) (pres) (RX) 2026-12-03T16:00:53 1008.34 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1192350000031b (Nordic TX) (all) (temp) (RX) 2026-12-03T16:00:53 7.95°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11936200001f51 (Nordic TX) (all) (humi) (RX) 2026-12-03T16:05:54 80.17%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b119362000189e6 (Nordic TX) (all) (pres) (RX) 2026-12-03T16:05:54 1008.38 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1193620000031a (Nordic TX) (all) (temp) (RX) 2026-12-03T16:05:54 7.94°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11948f00001f5f (Nordic TX) (all) (humi) (RX) 2026-12-03T16:10:55 80.31%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11948f000189e6 (Nordic TX) (all) (pres) (RX) 2026-12-03T16:10:55 1008.38 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11948f0000031d (Nordic TX) (all) (temp) (RX) 2026-12-03T16:10:55 7.97°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1195bb00001f64 (Nordic TX) (all) (humi) (RX) 2026-12-03T16:15:55 80.36%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1195bb000189ef (Nordic TX) (all) (pres) (RX) 2026-12-03T16:15:55 1008.47 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1195bb00000320 (Nordic TX) (all) (temp) (RX) 2026-12-03T16:15:55 8.00°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1196e800001f68 (Nordic TX) (all) (humi) (RX) 2026-12-03T16:20:56 80.40%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1196e8000189f8 (Nordic TX) (all) (pres) (RX) 2026-12-03T16:20:56 1008.56 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1196e800000325 (Nordic TX) (all) (temp) (RX) 2026-12-03T16:20:56 8.05°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11981500001f71 (Nordic TX) (all) (humi) (RX) 2026-12-03T16:25:57 80.49%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b119815000189fd (Nordic TX) (all) (pres) (RX) 2026-12-03T16:25:57 1008.61 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11981500000329 (Nordic TX) (all) (temp) (RX) 2026-12-03T16:25:57 8.09°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11994100001f7d (Nordic TX) (all) (humi) (RX) 2026-12-03T16:30:57 80.61%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11994100018a00 (Nordic TX) (all) (pres) (RX) 2026-12-03T16:30:57 1008.64 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1199410000032d (Nordic TX) (all) (temp) (RX) 2026-12-03T16:30:57 8.13°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b119a6e00001f7b (Nordic TX) (all) (humi) (RX) 2026-12-03T16:35:58 80.59%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b119a6e000189fa (Nordic TX) (all) (pres) (RX) 2026-12-03T16:35:58 1008.58 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b119a6e00000334 (Nordic TX) (all) (temp) (RX) 2026-12-03T16:35:58 8.20°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b119b9b00001f82 (Nordic TX) (all) (humi) (RX) 2026-12-03T16:40:59 80.66%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b119b9b000189ff (Nordic TX) (all) (pres) (RX) 2026-12-03T16:40:59 1008.63 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b119b9b0000033b (Nordic TX) (all) (temp) (RX) 2026-12-03T16:40:59 8.27°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b119cc700001f8e (Nordic TX) (all) (humi) (RX) 2026-12-03T16:45:59 80.78%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b119cc7000189f9 (Nordic TX) (all) (pres) (RX) 2026-12-03T16:45:59 1008.57 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b119cc700000342 (Nordic TX) (all) (temp) (RX) 2026-12-03T16:45:59 8.34°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b119df400001f97 (Nordic TX) (all) (humi) (RX) 2026-12-03T16:51:00 80.87%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b119df4000189f9 (Nordic TX) (all) (pres) (RX) 2026-12-03T16:51:00 1008.57 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b119df40000034c (Nordic TX) (all) (temp) (RX) 2026-12-03T16:51:00 8.44°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b119f2100001fa7 (Nordic TX) (all) (humi) (RX) 2026-12-03T16:56:01 81.03%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b119f21000189fa (Nordic TX) (all) (pres) (RX) 2026-12-03T16:56:01 1008.58 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b119f2100000358 (Nordic TX) (all) (temp) (RX) 2026-12-03T16:56:01 8.56°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11a04e00001f8b (Nordic TX) (all) (humi) (RX) 2026-12-03T17:01:02 80.75%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11a04e000189f8 (Nordic TX) (all) (pres) (RX) 2026-12-03T17:01:02 1008.56 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11a04e00000364 (Nordic TX) (all) (temp) (RX) 2026-12-03T17:01:02 8.68°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11a17a00001f85 (Nordic TX) (all) (humi) (RX) 2026-12-03T17:06:02 80.69%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11a17a000189fc (Nordic TX) (all) (pres) (RX) 2026-12-03T17:06:02 1008.60 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11a17a00000369 (Nordic TX) (all) (temp) (RX) 2026-12-03T17:06:02 8.73°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11a2a700001f91 (Nordic TX) (all) (humi) (RX) 2026-12-03T17:11:03 80.81%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11a2a700018a01 (Nordic TX) (all) (pres) (RX) 2026-12-03T17:11:03 1008.65 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11a2a70000036f (Nordic TX) (all) (temp) (RX) 2026-12-03T17:11:03 8.79°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11a3d400001fa0 (Nordic TX) (all) (humi) (RX) 2026-12-03T17:16:04 80.96%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11a3d400018a06 (Nordic TX) (all) (pres) (RX) 2026-12-03T17:16:04 1008.70 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11a3d40000037a (Nordic TX) (all) (temp) (RX) 2026-12-03T17:16:04 8.90°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11a50000001f89 (Nordic TX) (all) (humi) (RX) 2026-12-03T17:21:04 80.73%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11a50000018a0e (Nordic TX) (all) (pres) (RX) 2026-12-03T17:21:04 1008.78 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11a50000000382 (Nordic TX) (all) (temp) (RX) 2026-12-03T17:21:04 8.98°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11a62d00001f67 (Nordic TX) (all) (humi) (RX) 2026-12-03T17:26:05 80.39%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11a62d00018a14 (Nordic TX) (all) (pres) (RX) 2026-12-03T17:26:05 1008.84 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11a62d00000389 (Nordic TX) (all) (temp) (RX) 2026-12-03T17:26:05 9.05°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11a75a00001f53 (Nordic TX) (all) (humi) (RX) 2026-12-03T17:31:06 80.19%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11a75a00018a18 (Nordic TX) (all) (pres) (RX) 2026-12-03T17:31:06 1008.88 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11a75a00000386 (Nordic TX) (all) (temp) (RX) 2026-12-03T17:31:06 9.02°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11a88600001f3b (Nordic TX) (all) (humi) (RX) 2026-12-03T17:36:06 79.95%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11a88600018a14 (Nordic TX) (all) (pres) (RX) 2026-12-03T17:36:06 1008.84 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11a88600000381 (Nordic TX) (all) (temp) (RX) 2026-12-03T17:36:06 8.97°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11a9b300001f31 (Nordic TX) (all) (humi) (RX) 2026-12-03T17:41:07 79.85%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11a9b300018a17 (Nordic TX) (all) (pres) (RX) 2026-12-03T17:41:07 1008.87 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11a9b30000037b (Nordic TX) (all) (temp) (RX) 2026-12-03T17:41:07 8.91°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11aae000001f3a (Nordic TX) (all) (humi) (RX) 2026-12-03T17:46:08 79.94%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11aae000018a20 (Nordic TX) (all) (pres) (RX) 2026-12-03T17:46:08 1008.96 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11aae000000375 (Nordic TX) (all) (temp) (RX) 2026-12-03T17:46:08 8.85°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ac0c00001f34 (Nordic TX) (all) (humi) (RX) 2026-12-03T17:51:08 79.88%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ac0c00018a24 (Nordic TX) (all) (pres) (RX) 2026-12-03T17:51:08 1009.00 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ac0c00000373 (Nordic TX) (all) (temp) (RX) 2026-12-03T17:51:08 8.83°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ad3900001f47 (Nordic TX) (all) (humi) (RX) 2026-12-03T17:56:09 80.07%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ad3900018a2f (Nordic TX) (all) (pres) (RX) 2026-12-03T17:56:09 1009.11 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ad3900000370 (Nordic TX) (all) (temp) (RX) 2026-12-03T17:56:09 8.80°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ae6600001f74 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:01:10 80.52%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ae6600018a30 (Nordic TX) (all) (pres) (RX) 2026-12-03T18:01:10 1009.12 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ae6600000376 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:01:10 8.86°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11af9300001f81 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:06:11 80.65%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11af9300018a39 (Nordic TX) (all) (pres) (RX) 2026-12-03T18:06:11 1009.21 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11af9300000382 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:06:11 8.98°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11b0bf00001f82 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:11:11 80.66%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11b0bf00018a39 (Nordic TX) (all) (pres) (RX) 2026-12-03T18:11:11 1009.21 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11b0bf00000390 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:11:11 9.12°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11b1ec00001fa0 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:16:12 80.96%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11b1ec00018a3b (Nordic TX) (all) (pres) (RX) 2026-12-03T18:16:12 1009.23 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11b1ec000003a3 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:16:12 9.31°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11b31900001f97 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:21:13 80.87%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11b31900018a47 (Nordic TX) (all) (pres) (RX) 2026-12-03T18:21:13 1009.35 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11b319000003b8 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:21:13 9.52°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11b44500001f93 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:26:13 80.83%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11b44500018a43 (Nordic TX) (all) (pres) (RX) 2026-12-03T18:26:13 1009.31 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11b445000003d0 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:26:13 9.76°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11b57200001f9e (Nordic TX) (all) (humi) (RX) 2026-12-03T18:31:14 80.94%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11b57200018a49 (Nordic TX) (all) (pres) (RX) 2026-12-03T18:31:14 1009.37 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11b572000003e5 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:31:14 9.97°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11b69f00001f79 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:36:15 80.57%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11b69f00018a47 (Nordic TX) (all) (pres) (RX) 2026-12-03T18:36:15 1009.35 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11b69f000003f8 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:36:15 10.16°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11b7cb00001f5a (Nordic TX) (all) (humi) (RX) 2026-12-03T18:41:15 80.26%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11b7cb00018a4a (Nordic TX) (all) (pres) (RX) 2026-12-03T18:41:15 1009.38 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11b7cb00000400 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:41:15 10.24°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11b8f800001f59 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:46:16 80.25%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11b8f800018a4a (Nordic TX) (all) (pres) (RX) 2026-12-03T18:46:16 1009.38 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11b8f80000040a (Nordic TX) (all) (temp) (RX) 2026-12-03T18:46:16 10.34°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ba2500001f37 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:51:17 79.91%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ba2500018a52 (Nordic TX) (all) (pres) (RX) 2026-12-03T18:51:17 1009.46 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ba250000040b (Nordic TX) (all) (temp) (RX) 2026-12-03T18:51:17 10.35°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11bb5100001f21 (Nordic TX) (all) (humi) (RX) 2026-12-03T18:56:17 79.69%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11bb5100018a4e (Nordic TX) (all) (pres) (RX) 2026-12-03T18:56:17 1009.42 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11bb5100000401 (Nordic TX) (all) (temp) (RX) 2026-12-03T18:56:17 10.25°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11bc7e00001ef1 (Nordic TX) (all) (humi) (RX) 2026-12-03T19:01:18 79.21%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11bc7e00018a55 (Nordic TX) (all) (pres) (RX) 2026-12-03T19:01:18 1009.49 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11bc7e000003f3 (Nordic TX) (all) (temp) (RX) 2026-12-03T19:01:18 10.11°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11bdab00001ef6 (Nordic TX) (all) (humi) (RX) 2026-12-03T19:06:19 79.26%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11bdab00018a5c (Nordic TX) (all) (pres) (RX) 2026-12-03T19:06:19 1009.56 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11bdab000003e0 (Nordic TX) (all) (temp) (RX) 2026-12-03T19:06:19 9.92°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11bed800001f04 (Nordic TX) (all) (humi) (RX) 2026-12-03T19:11:20 79.40%
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11bed800018a5a (Nordic TX) (all) (pres) (RX) 2026-12-03T19:11:20 1009.54 hPa
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11bed8000003d4 (Nordic TX) (all) (temp) (RX) 2026-12-03T19:11:20 9.80°C
[2026-12-07T15:26:42] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11c00400001f26 (Nordic TX) (all) (humi) (RX) 2026-12-03T19:16:20 79.74%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11c00400018a62 (Nordic TX) (all) (pres) (RX) 2026-12-03T19:16:20 1009.62 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11c004000003cb (Nordic TX) (all) (temp) (RX) 2026-12-03T19:16:20 9.71°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11c13100001f3d (Nordic TX) (all) (humi) (RX) 2026-12-03T19:21:21 79.97%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11c13100018a65 (Nordic TX) (all) (pres) (RX) 2026-12-03T19:21:21 1009.65 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11c131000003ca (Nordic TX) (all) (temp) (RX) 2026-12-03T19:21:21 9.70°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11c25e00001f4a (Nordic TX) (all) (humi) (RX) 2026-12-03T19:26:22 80.10%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11c25e00018a6e (Nordic TX) (all) (pres) (RX) 2026-12-03T19:26:22 1009.74 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11c25e000003ce (Nordic TX) (all) (temp) (RX) 2026-12-03T19:26:22 9.74°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11c38a00001f50 (Nordic TX) (all) (humi) (RX) 2026-12-03T19:31:22 80.16%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11c38a00018a72 (Nordic TX) (all) (pres) (RX) 2026-12-03T19:31:22 1009.78 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11c38a000003d2 (Nordic TX) (all) (temp) (RX) 2026-12-03T19:31:22 9.78°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11c4b700001f53 (Nordic TX) (all) (humi) (RX) 2026-12-03T19:36:23 80.19%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11c4b700018a76 (Nordic TX) (all) (pres) (RX) 2026-12-03T19:36:23 1009.82 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11c4b7000003d9 (Nordic TX) (all) (temp) (RX) 2026-12-03T19:36:23 9.85°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11c5e400001f42 (Nordic TX) (all) (humi) (RX) 2026-12-03T19:41:24 80.02%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11c5e400018a78 (Nordic TX) (all) (pres) (RX) 2026-12-03T19:41:24 1009.84 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11c5e4000003db (Nordic TX) (all) (temp) (RX) 2026-12-03T19:41:24 9.87°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11c71000001f3c (Nordic TX) (all) (humi) (RX) 2026-12-03T19:46:24 79.96%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11c71000018a7f (Nordic TX) (all) (pres) (RX) 2026-12-03T19:46:24 1009.91 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11c710000003d7 (Nordic TX) (all) (temp) (RX) 2026-12-03T19:46:24 9.83°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11c83d00001f32 (Nordic TX) (all) (humi) (RX) 2026-12-03T19:51:25 79.86%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11c83d00018a81 (Nordic TX) (all) (pres) (RX) 2026-12-03T19:51:25 1009.93 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11c83d000003d4 (Nordic TX) (all) (temp) (RX) 2026-12-03T19:51:25 9.80°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11c96a00001f61 (Nordic TX) (all) (humi) (RX) 2026-12-03T19:56:26 80.33%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11c96a00018a82 (Nordic TX) (all) (pres) (RX) 2026-12-03T19:56:26 1009.94 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11c96a000003d7 (Nordic TX) (all) (temp) (RX) 2026-12-03T19:56:26 9.83°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ca9600001f55 (Nordic TX) (all) (humi) (RX) 2026-12-03T20:01:26 80.21%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ca9600018a82 (Nordic TX) (all) (pres) (RX) 2026-12-03T20:01:26 1009.94 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ca96000003dc (Nordic TX) (all) (temp) (RX) 2026-12-03T20:01:26 9.88°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11cbc300001f5b (Nordic TX) (all) (humi) (RX) 2026-12-03T20:06:27 80.27%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11cbc300018a87 (Nordic TX) (all) (pres) (RX) 2026-12-03T20:06:27 1009.99 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11cbc3000003df (Nordic TX) (all) (temp) (RX) 2026-12-03T20:06:27 9.91°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ccf000001f5f (Nordic TX) (all) (humi) (RX) 2026-12-03T20:11:28 80.31%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ccf000018a86 (Nordic TX) (all) (pres) (RX) 2026-12-03T20:11:28 1009.98 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ccf0000003df (Nordic TX) (all) (temp) (RX) 2026-12-03T20:11:28 9.91°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ce1d00001f7c (Nordic TX) (all) (humi) (RX) 2026-12-03T20:16:29 80.60%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ce1d00018a83 (Nordic TX) (all) (pres) (RX) 2026-12-03T20:16:29 1009.95 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ce1d000003e7 (Nordic TX) (all) (temp) (RX) 2026-12-03T20:16:29 9.99°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11cf4900001f8b (Nordic TX) (all) (humi) (RX) 2026-12-03T20:21:29 80.75%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11cf4900018a80 (Nordic TX) (all) (pres) (RX) 2026-12-03T20:21:29 1009.92 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11cf49000003f1 (Nordic TX) (all) (temp) (RX) 2026-12-03T20:21:29 10.09°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11d07600001f91 (Nordic TX) (all) (humi) (RX) 2026-12-03T20:26:30 80.81%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11d07600018a8b (Nordic TX) (all) (pres) (RX) 2026-12-03T20:26:30 1010.03 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11d076000003fe (Nordic TX) (all) (temp) (RX) 2026-12-03T20:26:30 10.22°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11d1a300001f7f (Nordic TX) (all) (humi) (RX) 2026-12-03T20:31:31 80.63%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11d1a300018a8d (Nordic TX) (all) (pres) (RX) 2026-12-03T20:31:31 1010.05 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11d1a30000040a (Nordic TX) (all) (temp) (RX) 2026-12-03T20:31:31 10.34°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11d2cf00001f74 (Nordic TX) (all) (humi) (RX) 2026-12-03T20:36:31 80.52%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11d2cf00018a90 (Nordic TX) (all) (pres) (RX) 2026-12-03T20:36:31 1010.08 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11d2cf00000412 (Nordic TX) (all) (temp) (RX) 2026-12-03T20:36:31 10.42°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11d3fc00001f6d (Nordic TX) (all) (humi) (RX) 2026-12-03T20:41:32 80.45%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11d3fc00018a9c (Nordic TX) (all) (pres) (RX) 2026-12-03T20:41:32 1010.20 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11d3fc0000041b (Nordic TX) (all) (temp) (RX) 2026-12-03T20:41:32 10.51°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11d52900001f7a (Nordic TX) (all) (humi) (RX) 2026-12-03T20:46:33 80.58%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11d52900018aa3 (Nordic TX) (all) (pres) (RX) 2026-12-03T20:46:33 1010.27 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11d52900000423 (Nordic TX) (all) (temp) (RX) 2026-12-03T20:46:33 10.59°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11d65500001f4a (Nordic TX) (all) (humi) (RX) 2026-12-03T20:51:33 80.10%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11d65500018aab (Nordic TX) (all) (pres) (RX) 2026-12-03T20:51:33 1010.35 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11d6550000042e (Nordic TX) (all) (temp) (RX) 2026-12-03T20:51:33 10.70°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11d78200001f4b (Nordic TX) (all) (humi) (RX) 2026-12-03T20:56:34 80.11%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11d78200018aaa (Nordic TX) (all) (pres) (RX) 2026-12-03T20:56:34 1010.34 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11d78200000431 (Nordic TX) (all) (temp) (RX) 2026-12-03T20:56:34 10.73°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11d8af00001f51 (Nordic TX) (all) (humi) (RX) 2026-12-03T21:01:35 80.17%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11d8af00018ab1 (Nordic TX) (all) (pres) (RX) 2026-12-03T21:01:35 1010.41 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11d8af00000438 (Nordic TX) (all) (temp) (RX) 2026-12-03T21:01:35 10.80°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11d9db00001f47 (Nordic TX) (all) (humi) (RX) 2026-12-03T21:06:35 80.07%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11d9db00018aba (Nordic TX) (all) (pres) (RX) 2026-12-03T21:06:35 1010.50 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11d9db00000440 (Nordic TX) (all) (temp) (RX) 2026-12-03T21:06:35 10.88°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11db0800001f46 (Nordic TX) (all) (humi) (RX) 2026-12-03T21:11:36 80.06%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11db0800018abf (Nordic TX) (all) (pres) (RX) 2026-12-03T21:11:36 1010.55 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11db080000044a (Nordic TX) (all) (temp) (RX) 2026-12-03T21:11:36 10.98°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11dc3500001f47 (Nordic TX) (all) (humi) (RX) 2026-12-03T21:16:37 80.07%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11dc3500018ac3 (Nordic TX) (all) (pres) (RX) 2026-12-03T21:16:37 1010.59 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11dc350000045c (Nordic TX) (all) (temp) (RX) 2026-12-03T21:16:37 11.16°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11dd6100001f0e (Nordic TX) (all) (humi) (RX) 2026-12-03T21:21:37 79.50%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11dd6100018acc (Nordic TX) (all) (pres) (RX) 2026-12-03T21:21:37 1010.68 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11dd6100000464 (Nordic TX) (all) (temp) (RX) 2026-12-03T21:21:37 11.24°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11de8e00001ef6 (Nordic TX) (all) (humi) (RX) 2026-12-03T21:26:38 79.26%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11de8e00018acf (Nordic TX) (all) (pres) (RX) 2026-12-03T21:26:38 1010.71 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11de8e00000464 (Nordic TX) (all) (temp) (RX) 2026-12-03T21:26:38 11.24°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11dfbb00001ecb (Nordic TX) (all) (humi) (RX) 2026-12-03T21:31:39 78.83%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11dfbb00018ad6 (Nordic TX) (all) (pres) (RX) 2026-12-03T21:31:39 1010.78 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11dfbb00000460 (Nordic TX) (all) (temp) (RX) 2026-12-03T21:31:39 11.20°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11e0e800001f10 (Nordic TX) (all) (humi) (RX) 2026-12-03T21:36:40 79.52%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11e0e800018ad1 (Nordic TX) (all) (pres) (RX) 2026-12-03T21:36:40 1010.73 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11e0e800000459 (Nordic TX) (all) (temp) (RX) 2026-12-03T21:36:40 11.13°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11e21400001f3e (Nordic TX) (all) (humi) (RX) 2026-12-03T21:41:40 79.98%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11e21400018acf (Nordic TX) (all) (pres) (RX) 2026-12-03T21:41:40 1010.71 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11e21400000472 (Nordic TX) (all) (temp) (RX) 2026-12-03T21:41:40 11.38°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11e34100001ff2 (Nordic TX) (all) (humi) (RX) 2026-12-03T21:46:41 81.78%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11e34100018ace (Nordic TX) (all) (pres) (RX) 2026-12-03T21:46:41 1010.70 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11e341000004a7 (Nordic TX) (all) (temp) (RX) 2026-12-03T21:46:41 11.91°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11e46e0000207d (Nordic TX) (all) (humi) (RX) 2026-12-03T21:51:42 83.17%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11e46e00018ac7 (Nordic TX) (all) (pres) (RX) 2026-12-03T21:51:42 1010.63 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11e46e0000050f (Nordic TX) (all) (temp) (RX) 2026-12-03T21:51:42 12.95°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11e59a00001ef1 (Nordic TX) (all) (humi) (RX) 2026-12-03T21:56:42 79.21%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11e59a00018ad5 (Nordic TX) (all) (pres) (RX) 2026-12-03T21:56:42 1010.77 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11e59a0000056c (Nordic TX) (all) (temp) (RX) 2026-12-03T21:56:42 13.88°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11e6c700001e1a (Nordic TX) (all) (humi) (RX) 2026-12-03T22:01:43 77.06%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11e6c700018ad7 (Nordic TX) (all) (pres) (RX) 2026-12-03T22:01:43 1010.79 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11e6c70000056f (Nordic TX) (all) (temp) (RX) 2026-12-03T22:01:43 13.91°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11e7f400001d7d (Nordic TX) (all) (humi) (RX) 2026-12-03T22:06:44 75.49%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11e7f400018add (Nordic TX) (all) (pres) (RX) 2026-12-03T22:06:44 1010.85 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11e7f400000573 (Nordic TX) (all) (temp) (RX) 2026-12-03T22:06:44 13.95°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11e92000001d70 (Nordic TX) (all) (humi) (RX) 2026-12-03T22:11:44 75.36%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11e92000018ae2 (Nordic TX) (all) (pres) (RX) 2026-12-03T22:11:44 1010.90 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11e92000000579 (Nordic TX) (all) (temp) (RX) 2026-12-03T22:11:44 14.01°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ea4d00001d66 (Nordic TX) (all) (humi) (RX) 2026-12-03T22:16:45 75.26%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ea4d00018ade (Nordic TX) (all) (pres) (RX) 2026-12-03T22:16:45 1010.86 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ea4d0000058f (Nordic TX) (all) (temp) (RX) 2026-12-03T22:16:45 14.23°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11eb7a00001d46 (Nordic TX) (all) (humi) (RX) 2026-12-03T22:21:46 74.94%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11eb7a00018ae4 (Nordic TX) (all) (pres) (RX) 2026-12-03T22:21:46 1010.92 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11eb7a00000596 (Nordic TX) (all) (temp) (RX) 2026-12-03T22:21:46 14.30°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11eca600001ced (Nordic TX) (all) (humi) (RX) 2026-12-03T22:26:46 74.05%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11eca600018ae7 (Nordic TX) (all) (pres) (RX) 2026-12-03T22:26:46 1010.95 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11eca600000596 (Nordic TX) (all) (temp) (RX) 2026-12-03T22:26:46 14.30°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11edd300001ca6 (Nordic TX) (all) (humi) (RX) 2026-12-03T22:31:47 73.34%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11edd300018aef (Nordic TX) (all) (pres) (RX) 2026-12-03T22:31:47 1011.03 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11edd30000059b (Nordic TX) (all) (temp) (RX) 2026-12-03T22:31:47 14.35°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ef0000001c56 (Nordic TX) (all) (humi) (RX) 2026-12-03T22:36:48 72.54%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ef0000018af6 (Nordic TX) (all) (pres) (RX) 2026-12-03T22:36:48 1011.10 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ef000000058d (Nordic TX) (all) (temp) (RX) 2026-12-03T22:36:48 14.21°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11f02d00001c46 (Nordic TX) (all) (humi) (RX) 2026-12-03T22:41:49 72.38%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11f02d00018af5 (Nordic TX) (all) (pres) (RX) 2026-12-03T22:41:49 1011.09 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11f02d0000057b (Nordic TX) (all) (temp) (RX) 2026-12-03T22:41:49 14.03°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11f15900001c23 (Nordic TX) (all) (humi) (RX) 2026-12-03T22:46:49 72.03%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11f15900018b00 (Nordic TX) (all) (pres) (RX) 2026-12-03T22:46:49 1011.20 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11f15900000559 (Nordic TX) (all) (temp) (RX) 2026-12-03T22:46:49 13.69°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11f28600001c08 (Nordic TX) (all) (humi) (RX) 2026-12-03T22:51:50 71.76%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11f28600018b01 (Nordic TX) (all) (pres) (RX) 2026-12-03T22:51:50 1011.21 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11f28600000536 (Nordic TX) (all) (temp) (RX) 2026-12-03T22:51:50 13.34°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11f3b300001c3f (Nordic TX) (all) (humi) (RX) 2026-12-03T22:56:51 72.31%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11f3b300018b12 (Nordic TX) (all) (pres) (RX) 2026-12-03T22:56:51 1011.38 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11f3b300000521 (Nordic TX) (all) (temp) (RX) 2026-12-03T22:56:51 13.13°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11f4df00001c5b (Nordic TX) (all) (humi) (RX) 2026-12-03T23:01:51 72.59%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11f4df00018b19 (Nordic TX) (all) (pres) (RX) 2026-12-03T23:01:51 1011.45 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11f4df00000512 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:01:51 12.98°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11f60c00001c74 (Nordic TX) (all) (humi) (RX) 2026-12-03T23:06:52 72.84%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11f60c00018b23 (Nordic TX) (all) (pres) (RX) 2026-12-03T23:06:52 1011.55 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11f60c00000500 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:06:52 12.80°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11f73900001c63 (Nordic TX) (all) (humi) (RX) 2026-12-03T23:11:53 72.67%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11f73900018b32 (Nordic TX) (all) (pres) (RX) 2026-12-03T23:11:53 1011.70 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11f739000004f1 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:11:53 12.65°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11f86500001c5f (Nordic TX) (all) (humi) (RX) 2026-12-03T23:16:53 72.63%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11f86500018b38 (Nordic TX) (all) (pres) (RX) 2026-12-03T23:16:53 1011.76 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11f865000004d9 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:16:53 12.41°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11f99200001c77 (Nordic TX) (all) (humi) (RX) 2026-12-03T23:21:54 72.87%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11f99200018b3d (Nordic TX) (all) (pres) (RX) 2026-12-03T23:21:54 1011.81 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11f992000004c2 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:21:54 12.18°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11fabf00001c7b (Nordic TX) (all) (humi) (RX) 2026-12-03T23:26:55 72.91%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11fabf00018b4b (Nordic TX) (all) (pres) (RX) 2026-12-03T23:26:55 1011.95 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11fabf000004b2 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:26:55 12.02°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11fbeb00001cae (Nordic TX) (all) (humi) (RX) 2026-12-03T23:31:55 73.42%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11fbeb00018b50 (Nordic TX) (all) (pres) (RX) 2026-12-03T23:31:55 1012.00 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11fbeb000004a3 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:31:55 11.87°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11fd1800001cc9 (Nordic TX) (all) (humi) (RX) 2026-12-03T23:36:56 73.69%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11fd1800018b4f (Nordic TX) (all) (pres) (RX) 2026-12-03T23:36:56 1011.99 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11fd180000049a (Nordic TX) (all) (temp) (RX) 2026-12-03T23:36:56 11.78°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11fe4500001ca9 (Nordic TX) (all) (humi) (RX) 2026-12-03T23:41:57 73.37%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11fe4500018b53 (Nordic TX) (all) (pres) (RX) 2026-12-03T23:41:57 1012.03 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11fe4500000489 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:41:57 11.61°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b11ff7200001ce3 (Nordic TX) (all) (humi) (RX) 2026-12-03T23:46:58 73.95%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b11ff7200018b5d (Nordic TX) (all) (pres) (RX) 2026-12-03T23:46:58 1012.13 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b11ff7200000478 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:46:58 11.44°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12009e00001cf0 (Nordic TX) (all) (humi) (RX) 2026-12-03T23:51:58 74.08%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12009e00018b60 (Nordic TX) (all) (pres) (RX) 2026-12-03T23:51:58 1012.16 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12009e00000471 (Nordic TX) (all) (temp) (RX) 2026-12-03T23:51:58 11.37°C
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1201cb00001cef (Nordic TX) (all) (humi) (RX) 2026-12-03T23:56:59 74.07%
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1201cb00018b6c (Nordic TX) (all) (pres) (RX) 2026-12-03T23:56:59 1012.28 hPa
[2026-12-07T15:26:43] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1201cb0000046a (Nordic TX) (all) (temp) (RX) 2026-12-03T23:56:59 11.30°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1202f800001cea (Nordic TX) (all) (humi) (RX) 2026-12-04T00:02:00 74.02%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1202f800018b77 (Nordic TX) (all) (pres) (RX) 2026-12-04T00:02:00 1012.39 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1202f80000045a (Nordic TX) (all) (temp) (RX) 2026-12-04T00:02:00 11.14°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12042400001ced (Nordic TX) (all) (humi) (RX) 2026-12-04T00:07:00 74.05%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12042400018b87 (Nordic TX) (all) (pres) (RX) 2026-12-04T00:07:00 1012.55 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12042400000448 (Nordic TX) (all) (temp) (RX) 2026-12-04T00:07:00 10.96°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12055100001cf8 (Nordic TX) (all) (humi) (RX) 2026-12-04T00:12:01 74.16%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12055100018b8b (Nordic TX) (all) (pres) (RX) 2026-12-04T00:12:01 1012.59 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12055100000438 (Nordic TX) (all) (temp) (RX) 2026-12-04T00:12:01 10.80°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12067e00001d0f (Nordic TX) (all) (humi) (RX) 2026-12-04T00:17:02 74.39%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12067e00018b94 (Nordic TX) (all) (pres) (RX) 2026-12-04T00:17:02 1012.68 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12067e0000042e (Nordic TX) (all) (temp) (RX) 2026-12-04T00:17:02 10.70°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1207aa00001d2f (Nordic TX) (all) (humi) (RX) 2026-12-04T00:22:02 74.71%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1207aa00018b9f (Nordic TX) (all) (pres) (RX) 2026-12-04T00:22:02 1012.79 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1207aa00000425 (Nordic TX) (all) (temp) (RX) 2026-12-04T00:22:02 10.61°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1208d700001d3f (Nordic TX) (all) (humi) (RX) 2026-12-04T00:27:03 74.87%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1208d700018bae (Nordic TX) (all) (pres) (RX) 2026-12-04T00:27:03 1012.94 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1208d70000041d (Nordic TX) (all) (temp) (RX) 2026-12-04T00:27:03 10.53°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b120a0400001d4a (Nordic TX) (all) (humi) (RX) 2026-12-04T00:32:04 74.98%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b120a0400018bb2 (Nordic TX) (all) (pres) (RX) 2026-12-04T00:32:04 1012.98 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b120a0400000414 (Nordic TX) (all) (temp) (RX) 2026-12-04T00:32:04 10.44°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b120b3000001d46 (Nordic TX) (all) (humi) (RX) 2026-12-04T00:37:04 74.94%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b120b3000018bbe (Nordic TX) (all) (pres) (RX) 2026-12-04T00:37:04 1013.10 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b120b3000000410 (Nordic TX) (all) (temp) (RX) 2026-12-04T00:37:04 10.40°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b120c5d00001d5b (Nordic TX) (all) (humi) (RX) 2026-12-04T00:42:05 75.15%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b120c5d00018bce (Nordic TX) (all) (pres) (RX) 2026-12-04T00:42:05 1013.26 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b120c5d00000406 (Nordic TX) (all) (temp) (RX) 2026-12-04T00:42:05 10.30°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b120d8a00001d7c (Nordic TX) (all) (humi) (RX) 2026-12-04T00:47:06 75.48%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b120d8a00018bde (Nordic TX) (all) (pres) (RX) 2026-12-04T00:47:06 1013.42 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b120d8a00000400 (Nordic TX) (all) (temp) (RX) 2026-12-04T00:47:06 10.24°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b120eb700001d96 (Nordic TX) (all) (humi) (RX) 2026-12-04T00:52:07 75.74%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b120eb700018bea (Nordic TX) (all) (pres) (RX) 2026-12-04T00:52:07 1013.54 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b120eb7000003fc (Nordic TX) (all) (temp) (RX) 2026-12-04T00:52:07 10.20°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b120fe300001dad (Nordic TX) (all) (humi) (RX) 2026-12-04T00:57:07 75.97%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b120fe300018bf3 (Nordic TX) (all) (pres) (RX) 2026-12-04T00:57:07 1013.63 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b120fe3000003f9 (Nordic TX) (all) (temp) (RX) 2026-12-04T00:57:07 10.17°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12111000001dbb (Nordic TX) (all) (humi) (RX) 2026-12-04T01:02:08 76.11%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12111000018c04 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:02:08 1013.80 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b121110000003f8 (Nordic TX) (all) (temp) (RX) 2026-12-04T01:02:08 10.16°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12123d00001dd7 (Nordic TX) (all) (humi) (RX) 2026-12-04T01:07:09 76.39%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12123d00018c08 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:07:09 1013.84 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12123d000003f6 (Nordic TX) (all) (temp) (RX) 2026-12-04T01:07:09 10.14°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12136900001dea (Nordic TX) (all) (humi) (RX) 2026-12-04T01:12:09 76.58%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12136900018c15 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:12:09 1013.97 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b121369000003f3 (Nordic TX) (all) (temp) (RX) 2026-12-04T01:12:09 10.11°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12149600001df7 (Nordic TX) (all) (humi) (RX) 2026-12-04T01:17:10 76.71%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12149600018c1b (Nordic TX) (all) (pres) (RX) 2026-12-04T01:17:10 1014.03 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b121496000003ef (Nordic TX) (all) (temp) (RX) 2026-12-04T01:17:10 10.07°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1215c300001e0f (Nordic TX) (all) (humi) (RX) 2026-12-04T01:22:11 76.95%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1215c300018c25 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:22:11 1014.13 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1215c3000003ec (Nordic TX) (all) (temp) (RX) 2026-12-04T01:22:11 10.04°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1216ef00001e28 (Nordic TX) (all) (humi) (RX) 2026-12-04T01:27:11 77.20%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1216ef00018c27 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:27:11 1014.15 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1216ef000003e7 (Nordic TX) (all) (temp) (RX) 2026-12-04T01:27:11 9.99°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12181c00001e4a (Nordic TX) (all) (humi) (RX) 2026-12-04T01:32:12 77.54%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12181c00018c35 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:32:12 1014.29 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12181c000003eb (Nordic TX) (all) (temp) (RX) 2026-12-04T01:32:12 10.03°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12194900001e28 (Nordic TX) (all) (humi) (RX) 2026-12-04T01:37:13 77.20%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12194900018c41 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:37:13 1014.41 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b121949000003f4 (Nordic TX) (all) (temp) (RX) 2026-12-04T01:37:13 10.12°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b121a7500001e4d (Nordic TX) (all) (humi) (RX) 2026-12-04T01:42:13 77.57%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b121a7500018c44 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:42:13 1014.44 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b121a75000003ed (Nordic TX) (all) (temp) (RX) 2026-12-04T01:42:13 10.05°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b121ba200001e5b (Nordic TX) (all) (humi) (RX) 2026-12-04T01:47:14 77.71%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b121ba200018c46 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:47:14 1014.46 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b121ba2000003ea (Nordic TX) (all) (temp) (RX) 2026-12-04T01:47:14 10.02°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b121ccf00001e80 (Nordic TX) (all) (humi) (RX) 2026-12-04T01:52:15 78.08%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b121ccf00018c57 (Nordic TX) (all) (pres) (RX) 2026-12-04T01:52:15 1014.63 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b121ccf000003e6 (Nordic TX) (all) (temp) (RX) 2026-12-04T01:52:15 9.98°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b121dfb00001e91 (Nordic TX) (all) (humi) (RX) 2026-12-04T01:57:15 78.25%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b121dfb00018c5b (Nordic TX) (all) (pres) (RX) 2026-12-04T01:57:15 1014.67 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b121dfb000003e2 (Nordic TX) (all) (temp) (RX) 2026-12-04T01:57:15 9.94°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b121f2800001eac (Nordic TX) (all) (humi) (RX) 2026-12-04T02:02:16 78.52%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b121f2800018c62 (Nordic TX) (all) (pres) (RX) 2026-12-04T02:02:16 1014.74 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b121f28000003df (Nordic TX) (all) (temp) (RX) 2026-12-04T02:02:16 9.91°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12205500001ec4 (Nordic TX) (all) (humi) (RX) 2026-12-04T02:07:17 78.76%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12205500018c6a (Nordic TX) (all) (pres) (RX) 2026-12-04T02:07:17 1014.82 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122055000003db (Nordic TX) (all) (temp) (RX) 2026-12-04T02:07:17 9.87°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12218200001ed2 (Nordic TX) (all) (humi) (RX) 2026-12-04T02:12:18 78.90%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12218200018c73 (Nordic TX) (all) (pres) (RX) 2026-12-04T02:12:18 1014.91 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122182000003d9 (Nordic TX) (all) (temp) (RX) 2026-12-04T02:12:18 9.85°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1222ae00001eef (Nordic TX) (all) (humi) (RX) 2026-12-04T02:17:18 79.19%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1222ae00018c74 (Nordic TX) (all) (pres) (RX) 2026-12-04T02:17:18 1014.92 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1222ae000003d8 (Nordic TX) (all) (temp) (RX) 2026-12-04T02:17:18 9.84°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1223db00001f00 (Nordic TX) (all) (humi) (RX) 2026-12-04T02:22:19 79.36%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1223db00018c77 (Nordic TX) (all) (pres) (RX) 2026-12-04T02:22:19 1014.95 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1223db000003d6 (Nordic TX) (all) (temp) (RX) 2026-12-04T02:22:19 9.82°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12250800001eff (Nordic TX) (all) (humi) (RX) 2026-12-04T02:27:20 79.35%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12250800018c7f (Nordic TX) (all) (pres) (RX) 2026-12-04T02:27:20 1015.03 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122508000003d2 (Nordic TX) (all) (temp) (RX) 2026-12-04T02:27:20 9.78°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12263400001f18 (Nordic TX) (all) (humi) (RX) 2026-12-04T02:32:20 79.60%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12263400018c87 (Nordic TX) (all) (pres) (RX) 2026-12-04T02:32:20 1015.11 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122634000003d0 (Nordic TX) (all) (temp) (RX) 2026-12-04T02:32:20 9.76°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12276100001f26 (Nordic TX) (all) (humi) (RX) 2026-12-04T02:37:21 79.74%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12276100018c8d (Nordic TX) (all) (pres) (RX) 2026-12-04T02:37:21 1015.17 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122761000003d1 (Nordic TX) (all) (temp) (RX) 2026-12-04T02:37:21 9.77°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12288e00001f1a (Nordic TX) (all) (humi) (RX) 2026-12-04T02:42:22 79.62%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12288e00018c95 (Nordic TX) (all) (pres) (RX) 2026-12-04T02:42:22 1015.25 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12288e000003d1 (Nordic TX) (all) (temp) (RX) 2026-12-04T02:42:22 9.77°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1229ba00001f34 (Nordic TX) (all) (humi) (RX) 2026-12-04T02:47:22 79.88%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1229ba00018c98 (Nordic TX) (all) (pres) (RX) 2026-12-04T02:47:22 1015.28 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1229ba000003cf (Nordic TX) (all) (temp) (RX) 2026-12-04T02:47:22 9.75°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b122ae700001f29 (Nordic TX) (all) (humi) (RX) 2026-12-04T02:52:23 79.77%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b122ae700018ca0 (Nordic TX) (all) (pres) (RX) 2026-12-04T02:52:23 1015.36 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122ae7000003cd (Nordic TX) (all) (temp) (RX) 2026-12-04T02:52:23 9.73°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b122c1400001f32 (Nordic TX) (all) (humi) (RX) 2026-12-04T02:57:24 79.86%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b122c1400018cac (Nordic TX) (all) (pres) (RX) 2026-12-04T02:57:24 1015.48 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122c14000003c5 (Nordic TX) (all) (temp) (RX) 2026-12-04T02:57:24 9.65°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b122d4000001f45 (Nordic TX) (all) (humi) (RX) 2026-12-04T03:02:24 80.05%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b122d4000018cac (Nordic TX) (all) (pres) (RX) 2026-12-04T03:02:24 1015.48 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122d40000003bf (Nordic TX) (all) (temp) (RX) 2026-12-04T03:02:24 9.59°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b122e6d00001f4b (Nordic TX) (all) (humi) (RX) 2026-12-04T03:07:25 80.11%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b122e6d00018cb5 (Nordic TX) (all) (pres) (RX) 2026-12-04T03:07:25 1015.57 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122e6d000003bd (Nordic TX) (all) (temp) (RX) 2026-12-04T03:07:25 9.57°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b122f9a00001f57 (Nordic TX) (all) (humi) (RX) 2026-12-04T03:12:26 80.23%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b122f9a00018cbc (Nordic TX) (all) (pres) (RX) 2026-12-04T03:12:26 1015.64 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b122f9a000003b9 (Nordic TX) (all) (temp) (RX) 2026-12-04T03:12:26 9.53°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1230c700001f5a (Nordic TX) (all) (humi) (RX) 2026-12-04T03:17:27 80.26%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1230c700018cc0 (Nordic TX) (all) (pres) (RX) 2026-12-04T03:17:27 1015.68 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1230c7000003b5 (Nordic TX) (all) (temp) (RX) 2026-12-04T03:17:27 9.49°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1231f300001f63 (Nordic TX) (all) (humi) (RX) 2026-12-04T03:22:27 80.35%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1231f300018cc3 (Nordic TX) (all) (pres) (RX) 2026-12-04T03:22:27 1015.71 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1231f3000003b2 (Nordic TX) (all) (temp) (RX) 2026-12-04T03:22:27 9.46°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12332000001f72 (Nordic TX) (all) (humi) (RX) 2026-12-04T03:27:28 80.50%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12332000018ccb (Nordic TX) (all) (pres) (RX) 2026-12-04T03:27:28 1015.79 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b123320000003af (Nordic TX) (all) (temp) (RX) 2026-12-04T03:27:28 9.43°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12344d00001f81 (Nordic TX) (all) (humi) (RX) 2026-12-04T03:32:29 80.65%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12344d00018cd1 (Nordic TX) (all) (pres) (RX) 2026-12-04T03:32:29 1015.85 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12344d000003ab (Nordic TX) (all) (temp) (RX) 2026-12-04T03:32:29 9.39°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12357900001f7e (Nordic TX) (all) (humi) (RX) 2026-12-04T03:37:29 80.62%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12357900018cd3 (Nordic TX) (all) (pres) (RX) 2026-12-04T03:37:29 1015.87 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b123579000003aa (Nordic TX) (all) (temp) (RX) 2026-12-04T03:37:29 9.38°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1236a600001f89 (Nordic TX) (all) (humi) (RX) 2026-12-04T03:42:30 80.73%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1236a600018ce3 (Nordic TX) (all) (pres) (RX) 2026-12-04T03:42:30 1016.03 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1236a6000003aa (Nordic TX) (all) (temp) (RX) 2026-12-04T03:42:30 9.38°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1237d300001f91 (Nordic TX) (all) (humi) (RX) 2026-12-04T03:47:31 80.81%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1237d300018ce8 (Nordic TX) (all) (pres) (RX) 2026-12-04T03:47:31 1016.08 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1237d3000003aa (Nordic TX) (all) (temp) (RX) 2026-12-04T03:47:31 9.38°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1238ff00001f94 (Nordic TX) (all) (humi) (RX) 2026-12-04T03:52:31 80.84%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1238ff00018ceb (Nordic TX) (all) (pres) (RX) 2026-12-04T03:52:31 1016.11 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1238ff000003a8 (Nordic TX) (all) (temp) (RX) 2026-12-04T03:52:31 9.36°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b123a2c00001fa0 (Nordic TX) (all) (humi) (RX) 2026-12-04T03:57:32 80.96%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b123a2c00018cf1 (Nordic TX) (all) (pres) (RX) 2026-12-04T03:57:32 1016.17 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b123a2c000003a8 (Nordic TX) (all) (temp) (RX) 2026-12-04T03:57:32 9.36°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b123b5900001fa9 (Nordic TX) (all) (humi) (RX) 2026-12-04T04:02:33 81.05%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b123b5900018cfa (Nordic TX) (all) (pres) (RX) 2026-12-04T04:02:33 1016.26 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b123b59000003a8 (Nordic TX) (all) (temp) (RX) 2026-12-04T04:02:33 9.36°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b123c8500001fac (Nordic TX) (all) (humi) (RX) 2026-12-04T04:07:33 81.08%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b123c8500018d04 (Nordic TX) (all) (pres) (RX) 2026-12-04T04:07:33 1016.36 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b123c85000003a8 (Nordic TX) (all) (temp) (RX) 2026-12-04T04:07:33 9.36°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b123db200001faf (Nordic TX) (all) (humi) (RX) 2026-12-04T04:12:34 81.11%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b123db200018d08 (Nordic TX) (all) (pres) (RX) 2026-12-04T04:12:34 1016.40 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b123db2000003a8 (Nordic TX) (all) (temp) (RX) 2026-12-04T04:12:34 9.36°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b123edf00001fa5 (Nordic TX) (all) (humi) (RX) 2026-12-04T04:17:35 81.01%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b123edf00018d12 (Nordic TX) (all) (pres) (RX) 2026-12-04T04:17:35 1016.50 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b123edf000003a6 (Nordic TX) (all) (temp) (RX) 2026-12-04T04:17:35 9.34°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12400c00001fb2 (Nordic TX) (all) (humi) (RX) 2026-12-04T04:22:36 81.14%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12400c00018d1a (Nordic TX) (all) (pres) (RX) 2026-12-04T04:22:36 1016.58 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12400c000003a2 (Nordic TX) (all) (temp) (RX) 2026-12-04T04:22:36 9.30°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12413800001fc5 (Nordic TX) (all) (humi) (RX) 2026-12-04T04:27:36 81.33%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12413800018d1d (Nordic TX) (all) (pres) (RX) 2026-12-04T04:27:36 1016.61 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1241380000039e (Nordic TX) (all) (temp) (RX) 2026-12-04T04:27:36 9.26°C
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12426500001fd1 (Nordic TX) (all) (humi) (RX) 2026-12-04T04:32:37 81.45%
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12426500018d28 (Nordic TX) (all) (pres) (RX) 2026-12-04T04:32:37 1016.72 hPa
[2026-12-07T15:26:44] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1242650000039f (Nordic TX) (all) (temp) (RX) 2026-12-04T04:32:37 9.27°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12439200001fd2 (Nordic TX) (all) (humi) (RX) 2026-12-04T04:37:38 81.46%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12439200018d2f (Nordic TX) (all) (pres) (RX) 2026-12-04T04:37:38 1016.79 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b124392000003a2 (Nordic TX) (all) (temp) (RX) 2026-12-04T04:37:38 9.30°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1244be00001fd5 (Nordic TX) (all) (humi) (RX) 2026-12-04T04:42:38 81.49%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1244be00018d3e (Nordic TX) (all) (pres) (RX) 2026-12-04T04:42:38 1016.94 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1244be000003a6 (Nordic TX) (all) (temp) (RX) 2026-12-04T04:42:38 9.34°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1245eb00001fd3 (Nordic TX) (all) (humi) (RX) 2026-12-04T04:47:39 81.47%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1245eb00018d39 (Nordic TX) (all) (pres) (RX) 2026-12-04T04:47:39 1016.89 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1245eb000003a9 (Nordic TX) (all) (temp) (RX) 2026-12-04T04:47:39 9.37°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12471800001fd6 (Nordic TX) (all) (humi) (RX) 2026-12-04T04:52:40 81.50%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12471800018d40 (Nordic TX) (all) (pres) (RX) 2026-12-04T04:52:40 1016.96 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b124718000003aa (Nordic TX) (all) (temp) (RX) 2026-12-04T04:52:40 9.38°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12484400001fcf (Nordic TX) (all) (humi) (RX) 2026-12-04T04:57:40 81.43%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12484400018d47 (Nordic TX) (all) (pres) (RX) 2026-12-04T04:57:40 1017.03 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b124844000003ab (Nordic TX) (all) (temp) (RX) 2026-12-04T04:57:40 9.39°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12497100001fc7 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:02:41 81.35%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12497100018d4a (Nordic TX) (all) (pres) (RX) 2026-12-04T05:02:41 1017.06 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b124971000003aa (Nordic TX) (all) (temp) (RX) 2026-12-04T05:02:41 9.38°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b124a9e00001fc9 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:07:42 81.37%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b124a9e00018d4b (Nordic TX) (all) (pres) (RX) 2026-12-04T05:07:42 1017.07 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b124a9e000003ab (Nordic TX) (all) (temp) (RX) 2026-12-04T05:07:42 9.39°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b124bca00001fc8 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:12:42 81.36%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b124bca00018d4f (Nordic TX) (all) (pres) (RX) 2026-12-04T05:12:42 1017.11 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b124bca000003a9 (Nordic TX) (all) (temp) (RX) 2026-12-04T05:12:42 9.37°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b124cf700001fc6 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:17:43 81.34%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b124cf700018d56 (Nordic TX) (all) (pres) (RX) 2026-12-04T05:17:43 1017.18 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b124cf7000003a7 (Nordic TX) (all) (temp) (RX) 2026-12-04T05:17:43 9.35°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b124e2400001fd4 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:22:44 81.48%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b124e2400018d5b (Nordic TX) (all) (pres) (RX) 2026-12-04T05:22:44 1017.23 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b124e24000003a6 (Nordic TX) (all) (temp) (RX) 2026-12-04T05:22:44 9.34°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b124f5000001fd4 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:27:44 81.48%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b124f5000018d68 (Nordic TX) (all) (pres) (RX) 2026-12-04T05:27:44 1017.36 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b124f50000003a5 (Nordic TX) (all) (temp) (RX) 2026-12-04T05:27:44 9.33°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12507d00001fd7 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:32:45 81.51%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12507d00018d6d (Nordic TX) (all) (pres) (RX) 2026-12-04T05:32:45 1017.41 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12507d000003a3 (Nordic TX) (all) (temp) (RX) 2026-12-04T05:32:45 9.31°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1251aa00001fdc (Nordic TX) (all) (humi) (RX) 2026-12-04T05:37:46 81.56%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1251aa00018d6f (Nordic TX) (all) (pres) (RX) 2026-12-04T05:37:46 1017.43 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1251aa000003a0 (Nordic TX) (all) (temp) (RX) 2026-12-04T05:37:46 9.28°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1252d700001fd7 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:42:47 81.51%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1252d700018d74 (Nordic TX) (all) (pres) (RX) 2026-12-04T05:42:47 1017.48 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1252d70000039f (Nordic TX) (all) (temp) (RX) 2026-12-04T05:42:47 9.27°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12540300001fdd (Nordic TX) (all) (humi) (RX) 2026-12-04T05:47:47 81.57%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12540300018d77 (Nordic TX) (all) (pres) (RX) 2026-12-04T05:47:47 1017.51 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1254030000039b (Nordic TX) (all) (temp) (RX) 2026-12-04T05:47:47 9.23°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12553000001fe2 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:52:48 81.62%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12553000018d7d (Nordic TX) (all) (pres) (RX) 2026-12-04T05:52:48 1017.57 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12553000000399 (Nordic TX) (all) (temp) (RX) 2026-12-04T05:52:48 9.21°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12565d00001fe2 (Nordic TX) (all) (humi) (RX) 2026-12-04T05:57:49 81.62%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12565d00018d89 (Nordic TX) (all) (pres) (RX) 2026-12-04T05:57:49 1017.69 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12565d00000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T05:57:49 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12578900001feb (Nordic TX) (all) (humi) (RX) 2026-12-04T06:02:49 81.71%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12578900018d8c (Nordic TX) (all) (pres) (RX) 2026-12-04T06:02:49 1017.72 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12578900000397 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:02:49 9.19°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1258b600001ff0 (Nordic TX) (all) (humi) (RX) 2026-12-04T06:07:50 81.76%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1258b600018d99 (Nordic TX) (all) (pres) (RX) 2026-12-04T06:07:50 1017.85 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1258b600000396 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:07:50 9.18°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1259e300001ff3 (Nordic TX) (all) (humi) (RX) 2026-12-04T06:12:51 81.79%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1259e300018da1 (Nordic TX) (all) (pres) (RX) 2026-12-04T06:12:51 1017.93 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1259e300000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:12:51 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b125b0f00001fff (Nordic TX) (all) (humi) (RX) 2026-12-04T06:17:51 81.91%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b125b0f00018da4 (Nordic TX) (all) (pres) (RX) 2026-12-04T06:17:51 1017.96 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b125b0f00000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:17:51 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b125c3c00002005 (Nordic TX) (all) (humi) (RX) 2026-12-04T06:22:52 81.97%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b125c3c00018da6 (Nordic TX) (all) (pres) (RX) 2026-12-04T06:22:52 1017.98 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b125c3c00000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:22:52 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b125d6900001fff (Nordic TX) (all) (humi) (RX) 2026-12-04T06:27:53 81.91%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b125d6900018daa (Nordic TX) (all) (pres) (RX) 2026-12-04T06:27:53 1018.02 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b125d6900000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:27:53 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b125e9500002003 (Nordic TX) (all) (humi) (RX) 2026-12-04T06:32:53 81.95%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b125e9500018dad (Nordic TX) (all) (pres) (RX) 2026-12-04T06:32:53 1018.05 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b125e9500000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:32:53 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b125fc200002001 (Nordic TX) (all) (humi) (RX) 2026-12-04T06:37:54 81.93%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b125fc200018db3 (Nordic TX) (all) (pres) (RX) 2026-12-04T06:37:54 1018.11 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b125fc200000395 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:37:54 9.17°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1260ef00001ff1 (Nordic TX) (all) (humi) (RX) 2026-12-04T06:42:55 81.77%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1260ef00018db5 (Nordic TX) (all) (pres) (RX) 2026-12-04T06:42:55 1018.13 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1260ef00000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:42:55 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12621c00001fe7 (Nordic TX) (all) (humi) (RX) 2026-12-04T06:47:56 81.67%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12621c00018db9 (Nordic TX) (all) (pres) (RX) 2026-12-04T06:47:56 1018.17 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12621c00000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:47:56 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12634800001fe3 (Nordic TX) (all) (humi) (RX) 2026-12-04T06:52:56 81.63%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12634800018dc9 (Nordic TX) (all) (pres) (RX) 2026-12-04T06:52:56 1018.33 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12634800000394 (Nordic TX) (all) (temp) (RX) 2026-12-04T06:52:56 9.16°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12647500001ff8 (Nordic TX) (all) (humi) (RX) 2026-12-04T06:57:57 81.84%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12647500018dcf (Nordic TX) (all) (pres) (RX) 2026-12-04T06:57:57 1018.39 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1264750000039b (Nordic TX) (all) (temp) (RX) 2026-12-04T06:57:57 9.23°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1265a200001ff8 (Nordic TX) (all) (humi) (RX) 2026-12-04T07:02:58 81.84%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1265a200018dd2 (Nordic TX) (all) (pres) (RX) 2026-12-04T07:02:58 1018.42 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1265a20000039b (Nordic TX) (all) (temp) (RX) 2026-12-04T07:02:58 9.23°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1266ce00001ff5 (Nordic TX) (all) (humi) (RX) 2026-12-04T07:07:58 81.81%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1266ce00018dd6 (Nordic TX) (all) (pres) (RX) 2026-12-04T07:07:58 1018.46 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1266ce0000039b (Nordic TX) (all) (temp) (RX) 2026-12-04T07:07:58 9.23°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1267fb00001ffd (Nordic TX) (all) (humi) (RX) 2026-12-04T07:12:59 81.89%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1267fb00018de0 (Nordic TX) (all) (pres) (RX) 2026-12-04T07:12:59 1018.56 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1267fb0000039c (Nordic TX) (all) (temp) (RX) 2026-12-04T07:12:59 9.24°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12692800001fff (Nordic TX) (all) (humi) (RX) 2026-12-04T07:18:00 81.91%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12692800018de6 (Nordic TX) (all) (pres) (RX) 2026-12-04T07:18:00 1018.62 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1269280000039c (Nordic TX) (all) (temp) (RX) 2026-12-04T07:18:00 9.24°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b126a5400001ff6 (Nordic TX) (all) (humi) (RX) 2026-12-04T07:23:00 81.82%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b126a5400018de6 (Nordic TX) (all) (pres) (RX) 2026-12-04T07:23:00 1018.62 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b126a540000039a (Nordic TX) (all) (temp) (RX) 2026-12-04T07:23:00 9.22°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b126b8100002005 (Nordic TX) (all) (humi) (RX) 2026-12-04T07:28:01 81.97%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b126b8100018de8 (Nordic TX) (all) (pres) (RX) 2026-12-04T07:28:01 1018.64 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b126b8100000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T07:28:01 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b126cae00002005 (Nordic TX) (all) (humi) (RX) 2026-12-04T07:33:02 81.97%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b126cae00018df0 (Nordic TX) (all) (pres) (RX) 2026-12-04T07:33:02 1018.72 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b126cae00000398 (Nordic TX) (all) (temp) (RX) 2026-12-04T07:33:02 9.20°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b126dda00002001 (Nordic TX) (all) (humi) (RX) 2026-12-04T07:38:02 81.93%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b126dda00018dfa (Nordic TX) (all) (pres) (RX) 2026-12-04T07:38:02 1018.82 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b126dda00000397 (Nordic TX) (all) (temp) (RX) 2026-12-04T07:38:02 9.19°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b126f070000200b (Nordic TX) (all) (humi) (RX) 2026-12-04T07:43:03 82.03%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b126f0700018dfd (Nordic TX) (all) (pres) (RX) 2026-12-04T07:43:03 1018.85 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b126f0700000395 (Nordic TX) (all) (temp) (RX) 2026-12-04T07:43:03 9.17°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1270340000200c (Nordic TX) (all) (humi) (RX) 2026-12-04T07:48:04 82.04%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12703400018e04 (Nordic TX) (all) (pres) (RX) 2026-12-04T07:48:04 1018.92 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12703400000392 (Nordic TX) (all) (temp) (RX) 2026-12-04T07:48:04 9.14°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1271610000200e (Nordic TX) (all) (humi) (RX) 2026-12-04T07:53:05 82.06%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12716100018e05 (Nordic TX) (all) (pres) (RX) 2026-12-04T07:53:05 1018.93 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12716100000391 (Nordic TX) (all) (temp) (RX) 2026-12-04T07:53:05 9.13°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12728d00002013 (Nordic TX) (all) (humi) (RX) 2026-12-04T07:58:05 82.11%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12728d00018e0c (Nordic TX) (all) (pres) (RX) 2026-12-04T07:58:05 1019.00 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12728d0000038d (Nordic TX) (all) (temp) (RX) 2026-12-04T07:58:05 9.09°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1273ba00002010 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:03:06 82.08%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1273ba00018e0d (Nordic TX) (all) (pres) (RX) 2026-12-04T08:03:06 1019.01 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1273ba00000387 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:03:06 9.03°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1274e70000201a (Nordic TX) (all) (humi) (RX) 2026-12-04T08:08:07 82.18%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1274e700018e13 (Nordic TX) (all) (pres) (RX) 2026-12-04T08:08:07 1019.07 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1274e700000382 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:08:07 8.98°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1276130000201d (Nordic TX) (all) (humi) (RX) 2026-12-04T08:13:07 82.21%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12761300018e16 (Nordic TX) (all) (pres) (RX) 2026-12-04T08:13:07 1019.10 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1276130000037c (Nordic TX) (all) (temp) (RX) 2026-12-04T08:13:07 8.92°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12774000002022 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:18:08 82.26%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12774000018e1f (Nordic TX) (all) (pres) (RX) 2026-12-04T08:18:08 1019.19 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12774000000377 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:18:08 8.87°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12786d00002036 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:23:09 82.46%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12786d00018e20 (Nordic TX) (all) (pres) (RX) 2026-12-04T08:23:09 1019.20 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12786d00000375 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:23:09 8.85°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12799900002046 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:28:09 82.62%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12799900018e28 (Nordic TX) (all) (pres) (RX) 2026-12-04T08:28:09 1019.28 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12799900000374 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:28:09 8.84°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b127ac600002046 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:33:10 82.62%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b127ac600018e20 (Nordic TX) (all) (pres) (RX) 2026-12-04T08:33:10 1019.20 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b127ac600000376 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:33:10 8.86°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b127bf300002052 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:38:11 82.74%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b127bf300018e27 (Nordic TX) (all) (pres) (RX) 2026-12-04T08:38:11 1019.27 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b127bf300000374 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:38:11 8.84°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b127d1f00002057 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:43:11 82.79%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b127d1f00018e2a (Nordic TX) (all) (pres) (RX) 2026-12-04T08:43:11 1019.30 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b127d1f00000376 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:43:11 8.86°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b127e4c00002054 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:48:12 82.76%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b127e4c00018e30 (Nordic TX) (all) (pres) (RX) 2026-12-04T08:48:12 1019.36 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b127e4c00000374 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:48:12 8.84°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b127f7900002055 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:53:13 82.77%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b127f7900018e3a (Nordic TX) (all) (pres) (RX) 2026-12-04T08:53:13 1019.46 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b127f7900000374 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:53:13 8.84°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1280a600002068 (Nordic TX) (all) (humi) (RX) 2026-12-04T08:58:14 82.96%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1280a600018e40 (Nordic TX) (all) (pres) (RX) 2026-12-04T08:58:14 1019.52 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1280a600000375 (Nordic TX) (all) (temp) (RX) 2026-12-04T08:58:14 8.85°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1281d20000206c (Nordic TX) (all) (humi) (RX) 2026-12-04T09:03:14 83.00%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1281d200018e45 (Nordic TX) (all) (pres) (RX) 2026-12-04T09:03:14 1019.57 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1281d200000376 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:03:14 8.86°C
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1282ff00002064 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:08:15 82.92%
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1282ff00018e4b (Nordic TX) (all) (pres) (RX) 2026-12-04T09:08:15 1019.63 hPa
[2026-12-07T15:26:45] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1282ff00000378 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:08:15 8.88°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12842c00002065 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:13:16 82.93%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12842c00018e55 (Nordic TX) (all) (pres) (RX) 2026-12-04T09:13:16 1019.73 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12842c00000374 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:13:16 8.84°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12855800002065 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:18:16 82.93%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12855800018e5e (Nordic TX) (all) (pres) (RX) 2026-12-04T09:18:16 1019.82 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12855800000375 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:18:16 8.85°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b12868500002063 (Nordic TX) (all) (humi) (RX) 2026-12-04T09:23:17 82.91%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b12868500018e66 (Nordic TX) (all) (pres) (RX) 2026-12-04T09:23:17 1019.90 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b12868500000378 (Nordic TX) (all) (temp) (RX) 2026-12-04T09:23:17 8.88°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b171e4600001a8d (Nordic TX) (all) (humi) (RX) 2026-12-07T20:59:50 67.97%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b171e4600019175 (Nordic TX) (all) (pres) (RX) 2026-12-07T20:59:50 1027.73 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b171e46000004df (Nordic TX) (all) (temp) (RX) 2026-12-07T20:59:50 12.47°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b171f7200001aa5 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:04:50 68.21%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b171f7200019167 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:04:50 1027.59 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b171f72000004d2 (Nordic TX) (all) (temp) (RX) 2026-12-07T21:04:50 12.34°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17209f00001ab7 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:09:51 68.39%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17209f00019162 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:09:51 1027.54 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17209f000004c8 (Nordic TX) (all) (temp) (RX) 2026-12-07T21:09:51 12.24°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1721cc00001ad1 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:14:52 68.65%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1721cc00019170 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:14:52 1027.68 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1721cc000004bd (Nordic TX) (all) (temp) (RX) 2026-12-07T21:14:52 12.13°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1722f800001ae3 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:19:52 68.83%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1722f80001916d (Nordic TX) (all) (pres) (RX) 2026-12-07T21:19:52 1027.65 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1722f8000004b0 (Nordic TX) (all) (temp) (RX) 2026-12-07T21:19:52 12.00°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17242500001b24 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:24:53 69.48%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17242500019159 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:24:53 1027.45 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b172425000004a3 (Nordic TX) (all) (temp) (RX) 2026-12-07T21:24:53 11.87°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17255200001b54 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:29:54 69.96%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17255200019151 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:29:54 1027.37 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17255200000495 (Nordic TX) (all) (temp) (RX) 2026-12-07T21:29:54 11.73°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17267f00001b58 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:34:55 70.00%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17267f00019146 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:34:55 1027.26 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17267f0000048a (Nordic TX) (all) (temp) (RX) 2026-12-07T21:34:55 11.62°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1727ab00001b74 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:39:55 70.28%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1727ab00019143 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:39:55 1027.23 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1727ab00000481 (Nordic TX) (all) (temp) (RX) 2026-12-07T21:39:55 11.53°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1728d800001b95 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:44:56 70.61%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1728d800019144 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:44:56 1027.24 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1728d80000047b (Nordic TX) (all) (temp) (RX) 2026-12-07T21:44:56 11.47°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b172a0500001b9c (Nordic TX) (all) (humi) (RX) 2026-12-07T21:49:57 70.68%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b172a0500019139 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:49:57 1027.13 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b172a0500000478 (Nordic TX) (all) (temp) (RX) 2026-12-07T21:49:57 11.44°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b172b3100001bb4 (Nordic TX) (all) (humi) (RX) 2026-12-07T21:54:57 70.92%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b172b3100019140 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:54:57 1027.20 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b172b310000047a (Nordic TX) (all) (temp) (RX) 2026-12-07T21:54:57 11.46°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b172c5e00001bbc (Nordic TX) (all) (humi) (RX) 2026-12-07T21:59:58 71.00%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b172c5e00019142 (Nordic TX) (all) (pres) (RX) 2026-12-07T21:59:58 1027.22 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b172c5e00000480 (Nordic TX) (all) (temp) (RX) 2026-12-07T21:59:58 11.52°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b172d8b00001bb4 (Nordic TX) (all) (humi) (RX) 2026-12-07T22:04:59 70.92%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b172d8b00019150 (Nordic TX) (all) (pres) (RX) 2026-12-07T22:04:59 1027.36 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b172d8b00000483 (Nordic TX) (all) (temp) (RX) 2026-12-07T22:04:59 11.55°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b172eb700001bc6 (Nordic TX) (all) (humi) (RX) 2026-12-07T22:09:59 71.10%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b172eb70001914c (Nordic TX) (all) (pres) (RX) 2026-12-07T22:09:59 1027.32 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b172eb700000486 (Nordic TX) (all) (temp) (RX) 2026-12-07T22:09:59 11.58°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b172fe400001bcd (Nordic TX) (all) (humi) (RX) 2026-12-07T22:15:00 71.17%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b172fe400019150 (Nordic TX) (all) (pres) (RX) 2026-12-07T22:15:00 1027.36 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b172fe400000484 (Nordic TX) (all) (temp) (RX) 2026-12-07T22:15:00 11.56°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17311100001bc8 (Nordic TX) (all) (humi) (RX) 2026-12-07T22:20:01 71.12%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1731110001914e (Nordic TX) (all) (pres) (RX) 2026-12-07T22:20:01 1027.34 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17311100000482 (Nordic TX) (all) (temp) (RX) 2026-12-07T22:20:01 11.54°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17323d00001bd2 (Nordic TX) (all) (humi) (RX) 2026-12-07T22:25:01 71.22%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17323d0001913e (Nordic TX) (all) (pres) (RX) 2026-12-07T22:25:01 1027.18 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17323d0000047b (Nordic TX) (all) (temp) (RX) 2026-12-07T22:25:01 11.47°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17336a00001bcb (Nordic TX) (all) (humi) (RX) 2026-12-07T22:30:02 71.15%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17336a0001914d (Nordic TX) (all) (pres) (RX) 2026-12-07T22:30:02 1027.33 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17336a00000477 (Nordic TX) (all) (temp) (RX) 2026-12-07T22:30:02 11.43°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17349700001bc3 (Nordic TX) (all) (humi) (RX) 2026-12-07T22:35:03 71.07%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1734970001914f (Nordic TX) (all) (pres) (RX) 2026-12-07T22:35:03 1027.35 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17349700000472 (Nordic TX) (all) (temp) (RX) 2026-12-07T22:35:03 11.38°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1735c400001bd2 (Nordic TX) (all) (humi) (RX) 2026-12-07T22:40:04 71.22%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1735c400019147 (Nordic TX) (all) (pres) (RX) 2026-12-07T22:40:04 1027.27 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1735c40000046d (Nordic TX) (all) (temp) (RX) 2026-12-07T22:40:04 11.33°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b1736f000001ca7 (Nordic TX) (all) (humi) (RX) 2026-12-07T22:45:04 73.35%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b1736f000019156 (Nordic TX) (all) (pres) (RX) 2026-12-07T22:45:04 1027.42 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b1736f000000476 (Nordic TX) (all) (temp) (RX) 2026-12-07T22:45:04 11.42°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17381d00001ba8 (Nordic TX) (all) (humi) (RX) 2026-12-07T22:50:05 70.80%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17381d0001914b (Nordic TX) (all) (pres) (RX) 2026-12-07T22:50:05 1027.31 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17381d00000512 (Nordic TX) (all) (temp) (RX) 2026-12-07T22:50:05 12.98°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17394a00001a8c (Nordic TX) (all) (humi) (RX) 2026-12-07T22:55:06 67.96%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17394a0001915c (Nordic TX) (all) (pres) (RX) 2026-12-07T22:55:06 1027.48 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b17394a0000056f (Nordic TX) (all) (temp) (RX) 2026-12-07T22:55:06 13.91°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b173a7600001a80 (Nordic TX) (all) (humi) (RX) 2026-12-07T23:00:06 67.84%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b173a7600019169 (Nordic TX) (all) (pres) (RX) 2026-12-07T23:00:06 1027.61 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b173a76000005b1 (Nordic TX) (all) (temp) (RX) 2026-12-07T23:00:06 14.57°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b173ba300001a65 (Nordic TX) (all) (humi) (RX) 2026-12-07T23:05:07 67.57%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b173ba300019168 (Nordic TX) (all) (pres) (RX) 2026-12-07T23:05:07 1027.60 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b173ba3000005ef (Nordic TX) (all) (temp) (RX) 2026-12-07T23:05:07 15.19°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b173cd000001a56 (Nordic TX) (all) (humi) (RX) 2026-12-07T23:10:08 67.42%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b173cd000019173 (Nordic TX) (all) (pres) (RX) 2026-12-07T23:10:08 1027.71 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b173cd00000062c (Nordic TX) (all) (temp) (RX) 2026-12-07T23:10:08 15.80°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b173dfc00001a43 (Nordic TX) (all) (humi) (RX) 2026-12-07T23:15:08 67.23%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b173dfc00019167 (Nordic TX) (all) (pres) (RX) 2026-12-07T23:15:08 1027.59 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b173dfc00000650 (Nordic TX) (all) (temp) (RX) 2026-12-07T23:15:08 16.16°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b173f2900001a1e (Nordic TX) (all) (humi) (RX) 2026-12-07T23:20:09 66.86%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b173f2900019156 (Nordic TX) (all) (pres) (RX) 2026-12-07T23:20:09 1027.42 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b173f2900000663 (Nordic TX) (all) (temp) (RX) 2026-12-07T23:20:09 16.35°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a31106b17405600001af3 (Nordic TX) (all) (humi) (RX) 2026-12-07T23:25:10 68.99%
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a32106b17405600019154 (Nordic TX) (all) (pres) (RX) 2026-12-07T23:25:10 1027.40 hPa
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a30106b174056000006bc (Nordic TX) (all) (temp) (RX) 2026-12-07T23:25:10 17.24°C
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] <== BT_ATT_OP_HANDLE_VAL_NOT Handle: 0021 Value: 3a3a10ffffffffffffffff (Nordic TX) (all) (all) (RX) (No more logs)
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] Closing l2cap_socket
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] hci_disconnect
[2026-12-07T15:26:46] [E6:C9:43:1A:6C:F5] Restored original HCI filter
[2026-12-07T15:26:46] Download from device: [E6:C9:43:1A:6C:F5] 2026-12-03 04:45:52 2026-12-07 15:25:52 (3840) (Ruuvi)
```

Microsoft's AI Overview gave me this information, though it's references never gave me valid sources. 
It had links to [ruuvitag-tech-spec-2021-08](ruuvitag-tech-spec-2021-08.pdf) 
and [ruuvitag-tech-spec-2023-04.pdf](ruuvitag-tech-spec-2023-04.pdf) which don't list the specifics.

## RuuviTag Log Length and Retention
A RuuviTag stores environmental sensor logs for up to 10 days, with data logged every 5 minutes 

## How the logging works
According to the official RuuviTag technical specifications, the device continuously broadcasts live sensor data at 0.8 Hz and simultaneously logs environmental sensor data at a 5‑minute interval. This means that for each 5‑minute window, a timestamped record of temperature, humidity, and pressure is saved in the device’s internal log buffer.

## Log retention period
The log buffer retains data for 10 days from the time of logging. After this period, older entries are overwritten, so the maximum historical data you can retrieve is 10 days of 5‑minute intervals (about 28,800 log entries).

## Reading the logs
You can read the stored history via the Nordic UART Service (NUS) over Bluetooth. The RuuviTag supports a “log read” command where you specify a start time and the device will return all log entries from that point to the end of the buffer . The log is always returned in chronological order, and when the buffer is empty, a special “no more logs” message is sent.

## Practical implications
* Maximum historical data: 10 days × 5‑minute intervals = ~28,800 entries.

* Data types: Temperature, humidity, and pressure (acceleration data is not logged in the same way).

* Access: Requires Bluetooth connection and proper NUS log read command; the Ruuvi app also shows up to 10 days of history 

* Overwrite behavior: Older logs are overwritten once the 10‑day limit is reached.

In short: The RuuviTag’s log length is 10 days of 5‑minute‑interval environmental data, with a maximum of ~28,800 entries, retrievable via NUS or the Ruuvi app 
