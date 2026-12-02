# sensorfleet

A bounded in-memory IoT telemetry engine. The original Python package remains unchanged and continues to parse timezone-aware ISO timestamps. The embedded C++11 companion uses fixed-capacity storage and caller-supplied 32-bit monotonic millisecond ticks.

## C++ capabilities

- Up to 8 devices, each with a 15-character ID and finite numeric bounds.
- Rejects unknown IDs, duplicate/invalid registration, NaN/infinity, out-of-range timestamp order, count overflow and non-finite accumulated sums.
- Uses modular sequence comparison so raw `millis()` values remain ordered across the 32-bit rollover. A timestamp advance must be non-zero and less than half the 32-bit range; larger gaps are ambiguous and rejected.
- Tracks lifetime count/alerts/average plus latest sample and a fixed 8-reading rolling average/min/max window.
- Invalid samples do not mutate telemetry state.

The C++ timestamp is a monotonic tick counter, not Unix time. The Arduino example passes raw `millis()`; do not divide it by 1000 before ingestion or rollover occurs at the 49.7-day Arduino clock wrap. The Python API retains ISO-8601 timestamps, so timestamp parsing semantics intentionally differ.

## Run tests

Python 3.10+ (standard library only):

```sh
python -m unittest discover -s tests -v
```

C++ host tests:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Arduino / ESP32 example

Install `arduino/SensorFleet` as an Arduino library and open `SensorFleet > IndicatorDemo`.

- Uno: potentiometer A0, alert LED D8.
- Classic ESP32: potentiometer GPIO34, alert LED GPIO18.
- Use an appropriate potentiometer voltage range for the board ADC and a current-limiting resistor for the LED.

GitHub Actions runs GCC/Clang host tests, Python regression tests, and Arduino CLI compile checks for Uno and classic ESP32. These checks do not verify real sensors, network transport, authentication, persistence, or device-to-device interoperability. The fleet is in-memory and not a secure production telemetry service.
