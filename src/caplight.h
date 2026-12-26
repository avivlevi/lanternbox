// Included by check.cpp.
// The light on the hero: he must not go dark at once in the shade, for one who runs that looks like flashing. How red the brightest dot of his cap is (0..255); -1: he is not in the picture
static int capLight(int w, int h) {
  float o[4], m[16], r[4]; engineFreeAt(o); engineView(m); const float x = o[0], y = 1.35f, z = o[1] - .12f - y * .18f;
  for (int i = 0; i < 4; i++) r[i] = m[i] * x + m[4 + i] * y + m[8 + i] * z + m[12 + i];
  const int N = 24, X = (int)((r[0] / r[3] * .5f + .5f) * w) - N / 2, Y = (int)((r[1] / r[3] * .5f + .5f) * h) - N / 2; if (X < 0 || Y < 0 || X + N > w || Y + N > h) return -1;
  u8 q[N * N * 4]; glBindFramebuffer(GL_FRAMEBUFFER, BF_); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(X, Y, N, N, GL_RGBA, GL_UNSIGNED_BYTE, q);
  int best = 0; for (int i = 0; i < N * N; i++) if (q[i * 4] > q[i * 4 + 1] * 2) best = std::max<int>(best, q[i * 4]);
  return best;
}
