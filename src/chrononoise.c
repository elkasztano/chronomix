/*
 * chmx_gradient.c -- 1D gradient noise that clusters values over days.
 *
 * The input is a Unix timestamp.  One base noise cell spans one day, so a
 * step of 86400 in the input advances the noise by exactly one cell.  The
 * output is summed from two octaves of base noise whose coordinate has been
 * displaced by a single domain-warp octave; the warp bunches the field into
 * clusters instead of an even alternation.
 *
 * The module is stateless and pure: the same (cfg, x, seed) tuple always
 * yields the same value, and calls may run concurrently.
 *
 * Hash source: chmx_splitmix64_seeded() from the project's PRNG module.  It
 * is declared here and resolved at link time, so this file adds no hash of
 * its own duplicating that one.
 *
 * Link with -lm (floor(), tanh()).
 */

#include <math.h>
#include <stdint.h>
#include "chronomix.h"

/* Input units per day: one base cell covers this span. */
#define CHMX_DAY_SECONDS 86400.0

/* Domain-separation salts that derive each octave's seed. */
#define CHMX_SALT_WARP 0x5DEECE66DULL
#define CHMX_SALT_OCT 0xA5A5A5A5ULL

/* Half-cell phase shift on the day coordinate.  Integer-day timestamps land
 * exactly on cell borders, where every octave returns 0.0; the shift keeps
 * real samples inside cells so the field varies from day to day. */
#define CHMX_LATTICE_OFFSET 0.5

/* Non-integer offset on the second octave, so it cannot repeat the phase of
 * the first one and share its zero crossings. */
#define CHMX_OCT_OFFSET 31.7

/* One octave of 1D gradient noise peaks at +-0.5, not +-1.0, so the octave
 * sum needs a factor of two to fill the -1.0 .. 1.0 range. */
#define CHMX_UNIT_GAIN 2.0

/* Fallback shaping strength when gain is missing or non-positive; tanh(0)
 * would collapse the whole field to 0.5. */
#define CHMX_DEFAULT_GAIN 2.0

/* Defined in the project's PRNG module (chmx_splitmix64_seeded). */
uint64_t chmx_splitmix64_seeded(uint64_t input, uint64_t seed);

/* Gradient of one integer cell: either -1.0 or +1.0, chosen by a hash bit.
 * Casting a negative cell to uint64_t wraps deterministically, so cells
 * before the epoch hash just as well as cells after it. */
static double chmx_grad(int64_t cell, uint64_t seed) {
  uint64_t h = chmx_splitmix64_seeded((uint64_t)cell, seed);
  return (h & 1u) ? 1.0 : -1.0;
}

/* Quintic fade curve, 6t^5 - 15t^4 + 10t^3, with zero first and second
 * derivative at both ends so cell borders join smoothly. */
static double chmx_fade(double t) {
  return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

/* One octave of 1D gradient noise.  Returns -0.5 .. 0.5. */
static double chmx_noise(double t, uint64_t seed) {
  double base = floor(t);
  int64_t cell = (int64_t)base;
  double frac = t - base;
  double u = chmx_fade(frac);
  double g0 = chmx_grad(cell, seed);
  double g1 = chmx_grad(cell + 1, seed);
  double n0 = g0 * frac;
  double n1 = g1 * (frac - 1.0);
  return n0 + u * (n1 - n0);
}

/*
 * Samples the field at timestamp x and returns a value in 0.0 .. 1.0.
 *
 * Starting point for an item-of-the-day app: {1.0, 0.75, 0.8, 2.0} -- one
 * cell per day, a warp wavelength near a day and a third, and a shaping
 * strength that spreads the output evenly across its range.  Raise warp_amp
 * for tighter clusters, lower gain for longer runs of the same item.
 */
double chmx_gradient_at(const chmx_Gradient *cfg, uint64_t x,
                        uint64_t seed) {
  double day = (double)x / CHMX_DAY_SECONDS + CHMX_LATTICE_OFFSET;
  double gain = cfg->gain;

  if (!(gain > 0.0)) {
    gain = CHMX_DEFAULT_GAIN;
  }

  /* One warp octave shifts the base coordinate, in base-cell units. */
  uint64_t warp_seed = chmx_splitmix64_seeded(CHMX_SALT_WARP, seed);
  double warp_freq = cfg->base_freq * cfg->warp_ratio;
  double warp = chmx_noise(day * warp_freq, warp_seed);
  double t = day * cfg->base_freq + cfg->warp_amp * warp;

  /* Two base octaves: the second runs at double frequency, half weight. */
  uint64_t oct_seed = chmx_splitmix64_seeded(CHMX_SALT_OCT, seed);
  double n0 = chmx_noise(t, seed);
  double n1 = chmx_noise(t * 2.0 + CHMX_OCT_OFFSET, oct_seed);

  /* Scaled octave sum fills -1.0 .. 1.0, then tanh spreads the bulk of the
   * distribution towards the ends without ever leaving the range. */
  double n = CHMX_UNIT_GAIN * (n0 + 0.5 * n1) / 1.5;
  double r = 0.5 + 0.5 * tanh(gain * n);

  if (r < 0.0) {
    r = 0.0;
  } else if (r > 1.0) {
    r = 1.0;
  }
  return r;
}

