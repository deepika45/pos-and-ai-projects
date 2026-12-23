# Payment Terminal Simulator

C++17 simulation of authorisation with retries, idempotent transaction IDs and reversals. The journal is in memory and the terminal is single threaded.

## Run

```sh
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/demo
```

All data is made up for demonstration.
