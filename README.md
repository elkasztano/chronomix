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
* **Optional Clustering (experimental):** `-g` swaps the hash for 1D gradient noise, so neighbouring timepoints share an item and runs of several events appear. This improves clustering but loses the uniform distribution of the default mode.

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
| `-u <pattern>` | `--output-pattern=<pattern>` | `strftime` pattern used for rendering timeline dates | Same as the `-f` pattern |
| `-s <date>` | `--start-date=<date>` | Human-readable starting timepoint | `now` |
| `-p <interval>` | `--step=<interval>` | Time step duration (e.g., `7800`, `2h10m`, `1d12h`). Units: `s`, `m`, `h`, `d`, `w` | `86400` (1 day) |
| `-n <count>` | `--count=<count>` | Number of timeline events to generate | `10` |
| `-i <file>` | `--item-file=<file>` | Path to line-based item file | Built-in fallback pool |
| `-O <file>` | `--out-file=<file>` | Path to output file | `stdout` |
| `-o <format>` | `--output-format=<format>` | Output format: `text`, `html`, `verbose`, `tsv` | `text` |
| `-d <seed>` | `--seed=<seed>` | Optional 64-bit seed modifier for SplitMix64 | `0` |
| `-g <args>` | `--gradient=<args>` | Cluster items with 1D gradient noise instead of plain SplitMix64 hashing. Pass `key=value` pairs separated by `:`, or `default` for the built-in values | disabled |
| `-H` | `--no-header` | Omit header from output | — |
| `-h` | `--help` | Display usage information and exit | — |
| `-V` | `--version` | Display program version and exit | — |

### Gradient Parameters (`-g`)

`-g` takes a list of `key=value` pairs separated by `:`. Pass `default` (alone) to enable the mode with every built-in value, or pass only the keys you want to change — the remaining keys keep their defaults.

Only the four keys below are accepted. Any other key, and any value that is not a number or that is not followed by `:` or the end of the argument, is rejected as malformed and aborts the run.

| Key | Meaning | Default |
| :--- | :--- | :--- |
| `base_freq=N` | Base noise cells per day. `1.0` means one cell per day | `1.0` |
| `warp_ratio=N` | Warp rate as a fraction of `base_freq`; the warp runs at `base_freq * warp_ratio` cells per day | `0.75` |
| `warp_amp=N` | Warp displacement, measured in base cells | `0.8` |
| `gain=N` | Output spread, applied as `0.5 + 0.5 * tanh(gain * n)` | `2.0` |

Examples that are accepted:

```bash
--gradient=default
--gradient=base_freq=0.25
--gradient=base_freq=1.25:warp_ratio=0.5:warp_amp=0.5:gain=1.8
```

Examples that are rejected:

```bash
--gradient=default=1                        # neither a key nor "default"
--gradient=warp_freq=0.5                    # unknown key, renamed to warp_ratio
--gradient=base_freq=abc                    # value is not a number
--gradient=base_freq=1.0,warp_amp=0.8       # wrong separator, ',' instead of ':'
```

## Usage Examples

### Basic Timeline Generation
Generate 10 daily events starting from the current time using an item file:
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

### Clustered Timeline with Gradient Noise
Generate 40 hourly events whose items form multi-hour clusters instead of changing every hour:
```bash
chronomix -i items.txt -n 40 -p 3600 -u '%d.%m.%Y %H:%M' -g base_freq=1.25:warp_amp=0.5:warp_ratio=0.5:gain=1.8
```

## Algorithms

### SplitMix64 PRNG

**SplitMix64** was designed by **Sebastiano Vigna**. It is a fast, high-quality pseudorandom number generator with excellent statistical properties.

- **Reference**: [SplitMix64 – Sebastiano Vigna](http://xorshift.di.unimi.it/splitmix64.c)

### Weighted Distribution Mapping

The **Weighted Distribution Mapping** algorithm (Fitness Proportionate Selection / Roulette Wheel Selection) converts the 64-bit SplitMix64 hash into a double-precision floating-point fraction between `0.0` and `1.0`. It scales this value against the pool's total weight and linearly accumulates individual item weights until reaching the threshold. For the default hash path this yields selection proportional to each item's configured weight.

- **Reference**: [Fitness proportionate selection – Wikipedia](https://en.wikipedia.org/wiki/Fitness_proportionate_selection)

The proportional guarantee holds only for the hash path: gradient mode supplies a fraction that is not uniform, so the effective proportions are skewed. See the next section.

### Gradient Noise Selection (experimental)

`-g` replaces the hash with a one-dimensional gradient noise field. The timestamp becomes a day coordinate, a single warp octave displaces that coordinate, and two base octaves — the second at twice the frequency and half the weight, offset by a fractional phase — are summed and shaped into `0.0 .. 1.0`. Every octave takes its gradient from `chmx_splitmix64_seeded` with its own salt, interpolated with the quintic fade curve. Sampling stays stateless and `O(1)`.

How the field behaves:

- **Cell size.** One base cell spans `86400 / base_freq` seconds, so `base_freq=1.0` gives one cell per day. A cell that does not divide your step interval walks against the calendar: `base_freq=1.25` is a 19.2 h cell, whose boundaries drift 4.8 h against midnight per day. Choose `base_freq` so the cell divides the step you generate with.
- **`warp_ratio` is relative.** The warp moves at `base_freq * warp_ratio` cells per day, so lowering `base_freq` slows the warp with it. Keeping that rate below `base_freq` — `warp_ratio` under about `1.0` — is what lets the warp bunch the field into multi-event clusters instead of adding step-to-step jitter.
- **Clusters come from lowering `base_freq`**, not from the warp. Runs lengthen roughly in proportion to the cell: with a five-item pool at a one-hour step, `base_freq=1.0` holds an item for about 4.8 h on average, `0.25` for about 20 h, and `0.125` for about 32 h.
- **`gain` is a threshold knob, not a field shaper.** `tanh` is monotone, so it cannot change quantile boundaries; it only decides where equal-width bucket edges land. Lowering it compresses the field towards the middle, which lengthens runs but starves the items at either end of the pool.
- **`gain=0.0` does not switch shaping off.** Zero or negative values are treated as unset and replaced by `2.0`, so a flat `0.5` is not reachable through the option.

**This mode is experimental.** Treat the parameter names, defaults and output distribution as subject to change. In particular, the parser accepts only `base_freq`, `warp_ratio`, `warp_amp` and `gain`.

**It is not uniformly distributing.** The field is bell-shaped rather than flat, so equal-width buckets of `0.0 .. 1.0` are not hit equally often and weighted pools do not receive their configured shares. Measured over 40 000 days with the default settings and a five-item pool:

| Configured weights | Actual share of events | Intended share |
| :--- | :--- | :--- |
| 1 : 1 : 1 : 1 : 1 | 17.3 / 22.6 / 20.1 / 22.7 / 17.3 % | 20 % each |
| 3 : 1 : 1 : 1 : 1 | 45.4 / 9.1 / 20.6 / 13.7 / 11.1 % | 42.9 / 14.3 % each |
| 5 : 1 : 1 : 1 : 5 | 38.5 / 11.4 / 0.1 / 11.5 / 38.5 % | 38.5 / 7.7 % each |

Use gradient mode when clustering is what you want from the timeline; use the default SplitMix64 mode when proportional selection matters.

## License

GPLv3
