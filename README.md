# chronomix

A fast, stateless procedural timeline generator written in C.

`chronomix` deterministically maps timestamps to items in an asset pool using non-cryptographic SplitMix64 hashing. Because it is entirely stateless, any point in time can be computed in `O(1)` constant time without simulating preceding events.

Conceptually, you can think of it as an "item of the day" generator — or more precisely, an "item of the second" — where longer step intervals simply skip the intervening seconds.

## Features

* **Stateless & Deterministic:** Instant `O(1)` random access to any past or future timepoint.
* **Weighted Probabilities:** Supports item weight distributions for non-uniform selection.
* **Flexible Formatting:** Uses standard POSIX `strftime` patterns for input parsing and output rendering.
* **Flexible Time Durations:** Supports human-readable time step strings (e.g., `2h10m`, `1d12h`, `45s`) or raw seconds.
* **Multiple Output Modes:** Formats timelines as plain text, HTML tables, verbose logging, or tab-separated values (TSV).

## Build

### Prerequisites

- **C compiler** — `gcc`, `clang`, or compatible (set via `CC` environment variable)
- **GNU Make**

### Compile

Navigate to the `chronomix` directory.
```bash
make
```
This produces the binary at `target/chronomix`.

### Install

The currently preferred way is to just create a symlink in a directory in your `PATH`.
```bash
ln -s $PWD/target/chronomix ~/bin
```

### Remove build artifacts

```bash
make clean
```

## Input File Format

Input files are line-based text files containing items and optional weights separated by a comma. If no weight is specified, the item defaults to a weight of `1.0`.

```text
Legendary Sword of SplitMix, 0.1
Mystic Shield of Protection, 0.2
Ancient Potion of Speed, 0.4
Cursed Ring of Modulo Bias, 0.05
Boots of Unlimited Parallelism, 0.25
```

### Output Example (Text)

```text
------
  1 2026-08-25 00:00 Ancient Potion of Speed
  2 2026-08-26 00:00 Cursed Ring of Modulo Bias
  3 2026-08-27 00:00 Ancient Potion of Speed
  4 2026-08-28 00:00 Mystic Shield of Protection
  5 2026-08-29 00:00 Mystic Shield of Protection
  6 2026-08-30 00:00 Ancient Potion of Speed
  7 2026-08-31 00:00 Boots of Unlimited Parallelism
  8 2026-09-01 00:00 Mystic Shield of Protection
  9 2026-09-02 00:00 Boots of Unlimited Parallelism
 10 2026-09-03 00:00 Ancient Potion of Speed
------
```

## Options

| Option | Long Flag | Description | Default |
| :--- | :--- | :--- | :--- |
| `-f <pattern>` | `--strftime-pattern=<pattern>` | `strftime` pattern used to parse the start date | `%Y-%m-%d %H:%M` |
| `-u <pattern>` | `--output-pattern=<pattern>` | `strftime` pattern used for rendering timeline dates | Same as `-f` pattern |
| `-s <date>` | `--start-date=<date>` | Human-readable starting timepoint | Latest step boundary relative to local midnight |
| `-p <interval>` | `--step=<interval>` | Time step duration (e.g., `7800`, `2h10m`, `1d12h`). Units: `s`, `m`, `h`, `d`, `w` | `86400` (1 day) |
| `-n <count>` | `--count=<count>` | Number of timeline events to generate | `10` |
| `-i <file>` | `--item-file=<file>` | Path to line-based item file | Built-in fallback pool |
| `-O <file>` | `--out-file=<file>` | Path to output file | `stdout` |
| `-o <format>` | `--output-format=<format>` | Output format: `text`, `html`, `verbose`, `tsv` | `text` |
| `-d <seed>` | `--seed=<seed>` | Optional 64-bit seed modifier for SplitMix64 | `0` |
| `-H` | `--no-header` | Omit header from output | — |
| `-h` | `--help` | Display usage information and exit | — |
| `-V` | `--version` | Display program version and exit | — |

## Usage Examples

### Basic Timeline Generation
Generate 10 daily events starting from local midnight using an item file:
```bash
chronomix -i items.txt
```

### Custom Start Date and Human-Readable Time Step
Generate 30 events starting on January 1st, 2027, occurring every 12 hours:
```bash
chronomix -i items.txt -s "2027-01-01 00:00" -p 12h -n 30
```

### Exporting HTML Output
Generate an HTML timeline table with zebra striping and direct output to a file:
```bash
chronomix -i items.txt -o html -O timeline.html
```

### Tab-Separated Output (TSV)
Generate TSV-formatted data without headers for downstream processing or scripting:
```bash
chronomix -i items.txt -o tsv -H -p 1d6h
```

## Algorithms

### SplitMix64 PRNG

**SplitMix64** was designed by **Sebastiano Vigna**. It is a fast, high-quality pseudorandom number generator with excellent statistical properties.

- **Reference**: [SplitMix64 – Sebastiano Vigna](http://xorshift.di.unimi.it/splitmix64.c)

### Weighted Distribution Mapping

The **Weighted Distribution Mapping** algorithm (Fitness Proportionate Selection / Roulette Wheel Selection) converts the 64-bit SplitMix64 hash into a double-precision floating-point fraction between `0.0` and `1.0`. It scales this value against the pool's total weight and linearly accumulates individual item weights until reaching the threshold. This guarantees unbiased entity selection strictly proportional to each item's configured weight.

- **Reference**: [Fitness proportionate selection – Wikipedia](https://en.wikipedia.org/wiki/Fitness_proportionate_selection)

## License

GPLv3
