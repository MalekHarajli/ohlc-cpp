# OHLC Market Data Tool (C++)

A small command-line tool written in C++17 that reads timestamped market data from a CSV file and computes **OHLC** (Open, High, Low, Close) values grouped by date.

This project was inspired by a Python data pipeline I built at Bayn Financial, where I ingested options and futures data from broker APIs into PostgreSQL to power live charting. I wanted to recreate just the OHLC computation step in C++ to get more hands-on with the language.

## What it does

1. Reads a CSV file with columns: `date,time,price`
2. Skips the header row and any malformed lines (with a warning to stderr)
3. Groups the rows by date
4. Computes OHLC for each day:
   - **Open**  – first price of the day
   - **High**  – highest price of the day
   - **Low**   – lowest price of the day
   - **Close** – last price of the day
5. Prints the results as a formatted table

## Build and run

With the included `Makefile`:

```bash
make        # builds the ohlc binary
make run    # builds and runs against data.csv
make clean  # removes the binary
```

Or directly with g++:

```bash
g++ -std=c++17 -Wall -Wextra -O2 -o ohlc ohlc.cpp
./ohlc data.csv
```

You can also pass a different CSV file as an argument:

```bash
./ohlc sample_aapl.csv
```

## Example output

```
Date                Open      High       Low     Close
------------------------------------------------------
2026-05-22        510.25    515.80    509.50    513.10
2026-05-23        513.50    520.10    513.50    519.40
2026-05-26        519.80    522.15    514.25    517.60
```

## Design notes

A few small decisions worth calling out:

- **`std::map` over `std::unordered_map`** – I wanted output sorted by date without having to sort at the end. `std::map` gives that for free since it's ordered by key.
- **`try_emplace` for the OHLC accumulation** – inserts a new `Bar` only on the first sighting of a date, otherwise updates the existing one in place. One lookup per row instead of two.
- **`-Wall -Wextra -O2`** in the Makefile so warnings show up at build time and the release build is optimized.
- **Malformed rows are skipped, not fatal** – real-world data is messy. The parser logs a warning and keeps going so one bad row can't kill the whole run.
- **Everything sits in an `ohlc` namespace** – keeps the public API (`readCSV`, `computeOHLC`, `printOHLC`) separated from `main` and avoids polluting global scope.

## File structure

```
ohlc-cpp/
├── ohlc.cpp          # Source code
├── Makefile          # Build rules
├── data.csv          # Default sample data
├── sample_aapl.csv   # Second sample dataset
├── .gitignore
└── README.md
```

## Possible extensions

If I came back to this, the natural next steps would be:

- Stream the file row-by-row through `computeOHLC` instead of loading the whole vector first, so it can handle datasets that don't fit in memory
- Write the OHLC bars back out to a CSV instead of just printing
- Add a unit test file (e.g. with Catch2) covering the parser and the OHLC math
