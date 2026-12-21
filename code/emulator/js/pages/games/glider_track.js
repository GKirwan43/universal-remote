// The winding track Glider is flown along (ui/pages/games/glider_track). Nothing is stored: it is worked
// out from the seed, so it goes on forever. Distances are in world units; y grows downwards.
class GliderTrack {
  static HALF = 320;                  // usual half-height
  static WIDTH_MAX = 3;               // widest it gets, times HALF
  // Waypoints of the middle line: how far apart, and how far above or below 0.
  static MID_SPACING = 1700;
  static MID_SWING = 240;
  // Each wall also strays from the middle line on its own.
  static TOP_SPACING = 1150;
  static BOTTOM_SPACING = 1495;
  static WALL_SWING = 50;
  // The width swells and pinches. Mostly it stays between MIN and USUAL; only the top of the random range
  // (above USUAL_SHARE) goes on up to WIDTH_MAX, so big stretches are rare.
  static WIDTH_SPACING = 5000;
  static WIDTH_MIN = 0.8;
  static WIDTH_USUAL = 1.45;
  static USUAL_SHARE = 0.85;
  static SALT_WIDTH = 0x1c2b3a5;
  static SALT_TOP = 0x2f6b1d3;
  static SALT_BOTTOM = 0x7a41c95;

  constructor(seed) { this.seed = seed; }

  // The same value in 0..1 every time for a waypoint and seed.
  static hash(index, seed) {
    let h = (Math.imul(index, 374761393) + Math.imul(seed, 668265263)) | 0;
    h = Math.imul(h ^ (h >>> 13), 1274126177);
    h ^= h >>> 16;
    return (h >>> 0) / 4294967296;
  }
  // Eases between the random values (0..1) of the waypoints either side of x.
  static wander(x, spacing, seed) {
    const t = x / spacing, index = Math.floor(t), u = t - index;
    const a = GliderTrack.hash(index, seed), b = GliderTrack.hash(index + 1, seed);
    return a + (b - a) * u * u * (3 - 2 * u);
  }

  mid(x) {                            // its middle line
    const T = GliderTrack;
    return (T.wander(x, T.MID_SPACING, this.seed) * 2 - 1) * T.MID_SWING;
  }
  width(x) {                          // times HALF
    const T = GliderTrack, rate = (T.WIDTH_USUAL - T.WIDTH_MIN) / T.USUAL_SHARE;
    const v = T.wander(x, T.WIDTH_SPACING, this.seed ^ T.SALT_WIDTH);
    if (v < T.USUAL_SHARE) return T.WIDTH_MIN + v * rate;
    // Goes on at the same rate and then gathers speed, so there's no kink.
    const slope = rate * (1 - T.USUAL_SHARE), u = (v - T.USUAL_SHARE) / (1 - T.USUAL_SHARE);
    return T.WIDTH_USUAL + slope * u + (T.WIDTH_MAX - T.WIDTH_USUAL - slope) * u * u;
  }
  walls(x) {
    const T = GliderTrack, m = this.mid(x), half = T.HALF * this.width(x);
    return {
      top: m - half - (T.wander(x, T.TOP_SPACING, this.seed ^ T.SALT_TOP) * 2 - 1) * T.WALL_SWING,
      bottom: m + half + (T.wander(x, T.BOTTOM_SPACING, this.seed ^ T.SALT_BOTTOM) * 2 - 1) * T.WALL_SWING,
    };
  }
  slope(x) { return (this.mid(x + 10) - this.mid(x - 10)) / 20; }   // of the middle line: down per unit to the right
}
