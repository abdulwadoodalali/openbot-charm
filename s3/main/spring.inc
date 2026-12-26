HaloSpringK halo_spring(float response, float damping) {
  const float dt = 1.0f / 60, w = 2 * HALO_PI / response, zw = damping * w, e = expf(-zw * dt);
  HaloSpringK k;
  if (damping < 0.999f) {
    const float wd = w * sqrtf(1 - damping * damping), c = cosf(wd * dt), s = sinf(wd * dt);
    k = {e * (c + zw / wd * s), e * s / wd, -e * w * w / wd * s, e * (c - zw / wd * s)};
  } else {
    k = {e * (1 + w * dt), e * dt, -e * w * w * dt, e * (1 - w * dt)};
  }
  return k;
}

void halo_spring_run(HaloSpring &s, const HaloSpringK &k, float dt) {
  int n = (int)(dt * 60 + 0.5f);
  n = n < 1 ? 1 : n > 6 ? 6 : n;
  for (int i = 0; i < n; i++) {
    const float d = s.x - s.target, nd = k.m00 * d + k.m01 * s.v;
    s.v = k.m10 * d + k.m11 * s.v;
    s.x = s.target + nd;
  }
  if (fabsf(s.x - s.target) < 0.0015f && fabsf(s.v) < 0.02f) s.x = s.target, s.v = 0;
}

