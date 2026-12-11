/* Diagnostic overlay (branch perf/diag): always on, refreshed once a second. Where a frame's time goes:
   line 1: fps, slowest frame, frames over 20 ms, pixels a point, mode (OFFSCREEN: no screen copy for the glass)
   line 2: per frame, ms: tick (app logic), draw (the page: its glass included), end, gpu (what the GPU still had to do
           at the end of the frame: glFinish), swap
   line 3: the glass inside draw, ms a frame: g1 = flush + copy of the screen (the wait for the GPU), g2 = the blurs;
           grabs a frame; calls; the screen */
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "ui/gfx.h"
#include "ui/text.h"
extern const char *stress_screen(void);
double dg_gl[4];
#ifdef SB_IOS
extern float ios_draw_scale(void);
extern unsigned ios_scene_tex(int *w, int *h);
#endif
static char line1[160], line2[160], line3[160];
void dg_frame(float cpuMs, float swapMs, int calls, float tickMs, float drawMs, float endMs, float gpuMs) {
  static Uint64 last, t0; static int n, over, callsSum; static float worst, tick, draw, end, gpu, swp; static double g0[4];
  Uint64 now = SDL_GetPerformanceCounter(), hz = SDL_GetPerformanceFrequency(); (void)cpuMs;
  if (!last) { last = t0 = now; return; }
  float dt = (float)((double)(now - last) * 1000.0 / (double)hz); last = now;
  n++; if (dt > worst) worst = dt; if (dt > 20.0f) over++; tick += tickMs; draw += drawMs; end += endMs; gpu += gpuMs; swp += swapMs; callsSum += calls;
  double el = (double)(now - t0) / (double)hz;
  if (el >= 1.0) {
    float scale = 0; const char *mode = "copy";
#ifdef SB_IOS
    scale = ios_draw_scale(); { int a, b; if (ios_scene_tex(&a, &b)) mode = "OFFSCREEN"; }
#endif
    double g1 = dg_gl[0] - g0[0], g2 = dg_gl[1] - g0[1], gn = dg_gl[3] - g0[3]; memcpy(g0, dg_gl, sizeof g0);
    snprintf(line1, sizeof line1, "%.0f fps  worst %.0f  slow %d  px/pt %.2f  %s", n / el, worst, over, scale, mode);
    snprintf(line2, sizeof line2, "ms/frame: tick %.1f draw %.1f end %.1f gpu %.1f swap %.1f", tick / n, draw / n, end / n, gpu / n, swp / n);
    snprintf(line3, sizeof line3, "glass: g1 %.1f g2 %.1f  grabs %.1f  calls %d  %s", g1 / n, g2 / n, gn / n, callsSum / n, stress_screen());
    n = over = callsSum = 0; worst = tick = draw = end = gpu = swp = 0; t0 = now;
  }
}
void dg_draw(void) {
  if (!line1[0]) return;
  gfx_rrect(4, 44, 340, 58, 8, RGBA(0, 0, 0, 205));
  text_draw(line1, 10, 47, 11, 700, RGBA(120, 255, 140, 255), 0, 330, ALIGN_LEFT);
  text_draw(line2, 10, 63, 10, 600, WHITE_A(235), 0, 330, ALIGN_LEFT);
  text_draw(line3, 10, 78, 10, 600, WHITE_A(235), 0, 330, ALIGN_LEFT);
}
