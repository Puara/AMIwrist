# AMIwrist

The AMIwrist is a controller for musical instrument augmentation (AMI).
It is part of the [Puara](https://github.com/Puara) framework.

The AMIwrist currently uses the [M5StickC](https://shop.m5stack.com/products/stick-c). Unfortunately, the embedded battery can only last around 30 min with the current firmware. Be advised to use a power bank or other USB-C power supply for longer performances.

## Configuration

The default network, OSC destinations, and thresholds are in `src/puara_defaults.h`. To change them on the device, connect to its Wi-Fi network (`AMIWrist_002`, password `mappings`) and open `http://192.168.4.1`. The device keeps the saved values when you upload a new firmware.

- `oscIP1`, `oscPORT1`, `oscIP2`, and `oscPORT2` are the two destinations of the OSC messages. The address `0.0.0.0` turns a destination off.
- `localPORT` is the local UDP port.
- `jabThreshold` is the change of acceleration that starts a jab, in g (1 g is 9.81 m/s²).
- `shakeThreshold` is the acceleration above which a movement counts as a shake, in g. Keep it above 1, because gravity alone reads 1 g.
- `lcdDelay` is the time before the screen turns off, in milliseconds.

An AMIwrist with a firmware older than puara-module 2.0.0 kept these values in a file, which this version does not read. Write down your settings before the update and enter them again on the web page. To return to the default values, erase the flash (PlatformIO "Erase Flash") and upload the firmware again.

## Orientation

`/ypr` sends the yaw, tilt, and roll in radians. Leave the AMIwrist flat and at rest for 2 seconds after it starts. It measures the offset of its gyroscope during that time, then sets the yaw to 0. The yaw grows clockwise (seen from above). The M5StickC has no compass, so the yaw drifts slowly.

At rest, the tilt and roll of `/ypr` are the values of `/tilt` and `/roll`, which come from the accelerometer alone. During a movement, those of `/ypr` stay closer to the real angles.

## OSC namespaces

Each address starts with the name of the device, which is its `device` and `id` from the configuration (`/AMIWrist_002` by default). The AMIwrist sends one OSC bundle about 12 times per second.

Sent with each sensor reading:

| Address | Values | Unit |
| --- | --- | --- |
| `/AMIWrist_002/accl` | 3 floats: X, Y, and Z acceleration | g, from -8 to 8. At rest, an axis that points up reads 1 |
| `/AMIWrist_002/gyro` | 3 floats: rotation speed about X, Y, and Z | degrees per second, from -2000 to 2000 |
| `/AMIWrist_002/ypr` | 3 floats: yaw, tilt, and roll (see [Orientation](#orientation)) | radians. Yaw and roll from -π to π, tilt from -π/2 to π/2 |
| `/AMIWrist_002/tilt` | 1 float: 0 when the X axis is horizontal, π/2 when it points up | radians, from -π/2 to π/2 |
| `/AMIWrist_002/roll` | 1 float: 0 when the Y axis points up, π/2 when the Z axis points up (lying flat) | radians, from -π to π |

Sent when a value changes:

| Address | Values | Unit |
| --- | --- | --- |
| `/AMIWrist_002/jab` | 3 floats: strength of the jab on X, Y, and Z. The sign is the direction, and 0 means no jab | g (difference between the highest and lowest of the last 10 readings) |
| `/AMIWrist_002/shake` | 3 floats: shake energy on X, Y, and Z. It grows during the movement and returns to 0 | no unit |
| `/AMIWrist_002/button` | 1 integer: 1 when button A (on the front) is pressed, 0 when it is released | none |
| `/AMIWrist_002/count` | 1 integer: presses so far in the current series. It returns to 0 when the series ends, about 200 ms after the last release | presses |
| `/AMIWrist_002/tap` | 1 integer: 1 after a single press, then 0 | none |
| `/AMIWrist_002/dtap` | 1 integer: 1 after a double press, then 0 | none |
| `/AMIWrist_002/ttap` | 1 integer: 1 after a triple press, then 0 | none |
| `/AMIWrist_002/time` | 1 integer: duration of the last press, except those longer than 5 seconds | milliseconds |

The floats are 32-bit numbers (OSC type `f`), and the integers are 32-bit numbers (OSC type `i`).

## Testing

`AMIwrist_tester.score` shows every OSC message of the AMIwrist in [ossia score](https://ossia.io) (version 3.9.1 or newer).

1. In the configuration of the AMIwrist, set `oscIP1` to the address of your computer and `oscPORT1` to 8000.
2. Open `AMIwrist_tester.score` and press play. The graphs show the last 10 seconds, and the boxes show the last values (newest first).
3. For a module with another name or id, rename `AMIWrist_002` in the device explorer of score.

"Time between messages" shows gaps in the Wi-Fi connection. It stays near 80 ms when every message arrives.

### More Info on the related [GuitarAMI](https://github.com/Puara/GuitarAMI) and [Puara](https://github.com/Puara) research

[https://www.edumeneses.com](https://www.edumeneses.com)

[http://www-new.idmil.org/project/guitarami/](http://www-new.idmil.org/project/guitarami/)

## Licensing

The code in this project is licensed under the MIT license, unless otherwise specified within the file.
