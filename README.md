# Trawing Pad
A way to use your trackpad as a makeshift drawing pad.

## Dependencies
 - libevdev

## Compile
```shell
$ make
$ make DESTDIR=<destdir> install
```

## Usage
Simply run the program with no arguments. You might need to add yourself to the
input group. You probably also want to disable your trackpad from your
compositor but unfortunately the exact method is compositor dependent. For
example, for riverwm:
```shell
$ riverctl list-inputs                          # List inputs
$ riverctl input <input-name> events disabled   # Disable input
$ riverctl input <input-name> events enabled    # Enable input
```

## How it works?
A virtual input device is created using uinput which forward all events from
real trackpad device. It turns out that there is little difference between
events generated from a trackpad and a drawingpad and they are distinguished by
properties set on the device. We have:
 - `INPUT_PROP_POINTER` set on trackpad
 - `INPUT_PROP_DIRECT` set on drawingpad

See [2. Input event codes — The Linux Kernel
documentation](https://www.kernel.org/doc/html/latest/input/event-codes.html)
for more details.
