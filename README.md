# sensorfleet

An in-memory IoT fleet telemetry engine. Register devices with valid measurement bounds, ingest finite numeric readings, detect out-of-range measurements, and calculate per-device counts, means and alert counts. No hardware connection, database, authentication or network server is included.

## Run Python tests

Python 3.10+ with no third-party packages:

```sh
python -m unittest discover -s tests -v
```

## C++ Arduino / ESP32 implementation

The Python fleet model is preserved. The embedded-friendly C++11 implementation is at `arduino/SensorFleet/src/SensorFleet.h`. It tracks at most eight devices using fixed-size storage and supports per-device bounds, timestamp ordering, counts, averages and alert totals.

A fixed-capacity `TelemetryQueue` buffers up to 16 samples without heap allocation. It uses a drop-newest policy when full and exposes a saturating dropped-sample counter. Invalid IDs and non-finite values are rejected without changing the queue. Calls must be serialized; the queue is not ISR/thread-safe and is volatile RAM only.

Device timestamps are uint32 ticks supplied by the caller, not Unix time. Ordering uses modular subtraction: forward deltas from 1 through 2^31-1 are accepted, while duplicates and ambiguous/backward deltas are rejected. This accepts normal wraparound while refusing ambiguous ordering. The Python version instead parses timezone-aware ISO timestamps.

Uno/ESP32 IndicatorDemo: Uno A0/D8; classic ESP32 GPIO34/GPIO18. No network API, authentication, persistent storage or encryption is provided.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

GitHub Actions runs host tests and board builds. Physical boards, calibrated sensors, concurrent access, communications and power-loss behavior remain unverified.