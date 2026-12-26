# AMIwrist

The AMIwrist is a controller for musical instrument augmentation (AMI).
It is part of the [Puara](https://github.com/Puara) framework.

The AMIwrist currently uses the [M5StickC](https://shop.m5stack.com/products/stick-c). Unfortunately, the embedded battery can only last around 30 min with the current firmware. Be advised to use a power bank or other USB-C power supply for longer performances.

## Configuration

The default network, OSC destinations, and thresholds are in `src/puara_defaults.h`. To change them on the device, connect to its Wi-Fi network (`AMIWrist_002`, password `mappings`) and open `http://192.168.4.1`. The device keeps the saved values when you upload a new firmware.

- `oscIP1`, `oscPORT1`, `oscIP2`, and `oscPORT2` are the two destinations of the OSC messages. The address `0.0.0.0` turns a destination off.
- `localPORT` is the local UDP port.
- `jabThreshold`, `shakeThreshold`, and `lcdDelay` (in milliseconds) set the gestures and the screen.

An AMIwrist with a firmware older than puara-module 2.0.0 kept these values in a file, which this version does not read. Write down your settings before the update and enter them again on the web page. To return to the default values, erase the flash (PlatformIO "Erase Flash") and upload the firmware again.

## Orientation

`/ypr` sends the yaw, tilt, and roll in radians. Leave the AMIwrist flat and at rest for 2 seconds after it starts. It measures the offset of its gyroscope during that time, then sets the yaw to 0. The yaw grows clockwise (seen from above). The M5StickC has no compass, so the yaw drifts slowly.

At rest, the tilt and roll of `/ypr` are the values of `/tilt` and `/roll`, which come from the accelerometer alone. During a movement, those of `/ypr` stay closer to the real angles.

## OSC namespaces

- continuous:
  - /AMIwrist_XXX/raw/accl [float] [float] [float] (in m/s^2)
  - /AMIwrist_XXX/raw/gyro [float] [float] [float] (in radians per second)
- discrete:
  - /AMIwrist_XXX/instrument/buttonA [0 or 1]
  - /AMIwrist_XXX/instrument/buttonB [0 or 1]
  - /AMIwrist_XXX/battery [int] (percentage)
  - /AMIwrist_XXX/vbattery [float] (in Volts)
- Instrument:
  - /AMIwrist_XXX/ypr [float] [float] [float] (yaw, tilt, and roll in radians)
  - /AMIwrist_XXX/instrument/jabxyz [float] [float] [float]
  - /AMIwrist_XXX/instrument/shakexyz [float] [float] [float]

### More Info on the related [GuitarAMI](https://github.com/Puara/GuitarAMI) and [Puara](https://github.com/Puara) research

[https://www.edumeneses.com](https://www.edumeneses.com)

[http://www-new.idmil.org/project/guitarami/](http://www-new.idmil.org/project/guitarami/)

## Licensing

The code in this project is licensed under the MIT license, unless otherwise specified within the file.
