# Temperature Sensore Reverse Engineering

This project contains the Arduino Sketch that I built to decode a temperature
sensor packets, with no access to its documentation datasheet.

## Thought process

With the use of Saleae Logic, I was able to read the signals sent periodically
by the temperature sensor.

I then tried different decoders such as UART, SCI and so on, but none worked.
After some research, I stumble across a length-based encoding. This means that
the delta between two highs represent either a 0 or a 1.

I measured the lowest length within a data chunk between two high rises, and I
repeated the process for the greatest length. I computed the mean and this gave
me the following sceme :
- 0 : between 1450 and 1975 microseconds inbetween two high rises
- 1 : between 1975 and 2500 microseconds inbetween two high rises

Now that I know how to parse the packet, I need to understand what it stores.

Across different measures, incrementing each by 0.1°c, I was able to determine
what changed and what did not.

What can change on the temperature sensor :
- temperature : marketed as measure up to 50°c and has a single digit floating
point,
- channel : the sensor sends the measure through radio waves and encodes an ID
to represent the channel it sends to. There are three channels : 1, 2 and 3.
That's pretty much it.

So, for the same temperature, I switched between all three channels to know
where the channel ID was encoded. Then, I controled my room temperature and got
to lower temperature, step by step, on the same channel to avoid noisy change,
and I understood where and how the temperature was encoded.

The packet is encoded as such (MSB to LDB) :
- 1 byte : I never understood what it stored, the value changed every time the
sensor was restarted, but stood somewhat consistent across measures,
- 3 bits : The channel ID (0b00 -> 1, 0b01 -> 2, 0b10 -> 3),
- 12 bits : The temperature. It is encoded in hex base
- 12 bits : What seems to be a checksum. This stays consistent regardless of the
sensor shutdown, the temperature, the channel ID and any other factor. I believe
it is used to confirm the packet was emitted by the sensor and not another
device.

## The code

The code is accessible in [./temperature-sensor-reader.ino](./temperature-sensor-reader.ino).

It is documented in french because it was destinated for someone who does not
understand english well enough, so I translated the source code, but the logic
remains the same.
