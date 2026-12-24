# sensorfleet

An in-memory IoT fleet telemetry engine. Register devices with valid measurement bounds, ingest finite numeric readings with timezone-aware timestamps, detect out-of-range measurements, and calculate per-device counts, means and alert counts. It enforces strictly increasing timestamps for each device. No hardware connection, database, authentication or network server is included.

## Run tests

Python 3.10+ with no third-party packages:

```sh
python -m unittest discover -s tests -v
```

## Example

```python
from sensorfleet import Fleet
fleet = Fleet()
fleet.register("soil-1", 20, 80)
print(fleet.ingest("soil-1", 18, "2026-01-01T00:00:00Z"))
```

## C++ Arduino / ESP32 implementation

The Python fleet model is preserved. The embedded-friendly C++11 version is at `arduino/SensorFleet/src/SensorFleet.h`. It tracks at most eight devices with fixed-size storage and supports per-device bounds, timestamp ordering, counts, averages and alert totals.

A fixed-capacity `TelemetryQueue` now buffers up to 16 samples without heap allocation. It uses a drop-newest policy when full and exposes a saturating dropped-sample counter. Invalid IDs, non-finite values and overlong IDs are rejected without changing the queue. FIFO ordering and wrap-around of the ring indices are covered by host tests.

The queue is not thread-safe or ISR-safe. Protect calls or serialize access in the board application; do not call it concurrently from a Wi-Fi callback and main loop without a critical section. It is volatile RAM only: a reset loses queued samples. Add a persistent journal and explicit transport acknowledgements if loss across resets or delivery guarantees matter.

Devices use 15-character IDs and integer timestamps supplied by the caller, unlike Python's timezone-aware ISO timestamps. No network API, authentication, persistent storage or encryption is provided. Existing IndicatorDemo pin mapping: Uno A0/D8; classic ESP32 GPIO34/GPIO18.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

GitHub Actions attempts host tests and board builds. Physical boards, calibrated sensors, concurrent access, communications and power-loss behavior remain unverified.
