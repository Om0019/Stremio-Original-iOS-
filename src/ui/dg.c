/* Diagnostic overlay (branch perf/diag): always on. One line of numbers over every screen, refreshed once a second:
   fps, the slowest frame, frames over 16.7 ms, cpu and swap time, draw calls, pixels a point, time in the glass (grab+blur)
   and in offscreen targets, and the screen's name. */
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "ui/gfx.h"
#include "ui/text.h"
extern double ph_grab_ms, gfx_tgt_ms;
extern const char *stress_screen(void);
#ifdef SB_IOS
extern float ios_draw_scale(void);
extern unsigned ios_scene_tex(int *w, int *h);
#endif
static char line1[160], line2[160];
void dg_frame(float cpuMs, float swapMs, int calls) {
  static Uint64 last, t0; static int n, over; static float worst, cpu, swp, glass0, tgt0, glassSum, tgtSum; static int callsSum;
  Uint64 now = SDL_GetPerformanceCounter(), hz = SDL_GetPerformanceFrequency();
  if (!last) { last = t0 = now; return; }
  float dt = (float)((double)(now - last) * 1000.0 / (double)hz); last = now;
  n++; if (dt > worst) worst = dt; if (dt > 20.0f) over++; cpu += cpuMs; swp += swapMs; callsSum += calls;
  double el = (double)(now - t0) / (double)hz;
  if (el >= 1.0) {
    float scale = 0;
#ifdef SB_IOS
    scale = ios_draw_scale();
#endif
    glassSum = (float)(ph_grab_ms - glass0); glass0 = (float)ph_grab_ms; tgtSum = (float)(gfx_tgt_ms - tgt0); tgt0 = (float)gfx_tgt_ms;
    const char *mode = "copy";
#ifdef SB_IOS
    { int a, b; if (ios_scene_tex(&a, &b)) mode = "OFFSCREEN"; }
#endif
    snprintf(line1, sizeof line1, "%.0f fps  worst %.0f ms  slow %d  px/pt %.2f  %s", n / el, worst, over, scale, mode);
    snprintf(line2, sizeof line2, "cpu %.1f swap %.1f  glass %.0f tgt %.0f ms/s  calls %d  %s", cpu / n, swp / n, glassSum, tgtSum, callsSum / n, stress_screen());
    n = over = callsSum = 0; worst = cpu = swp = 0; t0 = now;
  }
}
void dg_draw(void) {
  if (!line1[0]) return;
  gfx_rrect(4, 44, 340, 40, 8, RGBA(0, 0, 0, 200));
  text_draw(line1, 10, 47, 11, 700, RGBA(120, 255, 140, 255), 0, 330, ALIGN_LEFT);
  text_draw(line2, 10, 64, 10, 600, WHITE_A(230), 0, 330, ALIGN_LEFT);
}
