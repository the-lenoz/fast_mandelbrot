#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
#include <math.h>
#include <stdint.h>

typedef struct
{
  float x1;
  float y1;
  float x2;
  float y2;
} rect;

#define MAX_ITER 500
#define BASIC_ITER 80

int width = 800, height = 800;
const double threshold = 10.0;
uint32_t palette[MAX_ITER + 1];

static uint32_t n_to_color(int n, int iterations)
{
  double t = (double)n / iterations;

  double w = 2.0 * M_PI * 5.0 * t;

  uint32_t r = (uint32_t)(127.5 * (1.0 + sin(w + 0.0)));
  uint32_t g = (uint32_t)(127.5 * (1.0 + sin(w + 2.09439510239)));
  uint32_t b = (uint32_t)(127.5 * (1.0 + sin(w + 4.18879020479)));

  return (r << 16) | (g << 8) | b;
}

static void init_palette(int iterations)
{
  for (int i = 0; i < iterations; ++i)
    palette[i] = n_to_color(i, iterations);
  palette[iterations] = 0x000000;
}

static inline int precheck(double x, double y)
{
  if ((x + 1) * (x + 1) + y * y <= 1.0 / 16)
    return 1;

  double q = (x - 0.25) * (x - 0.25) + y * y;

  return q * (q + x - 0.25) <= 0.25 * y * y;
}

void render(rect coords, SDL_Window *win, SDL_Surface *surface, int iterations)
{
  if (iterations > MAX_ITER)
    iterations = MAX_ITER;

  SDL_LockSurface(surface);
  uint8_t *pixels_arr = (uint8_t *)(surface->pixels);
  double point_x, point_y;

  init_palette(iterations);

  double z_re, z_im;

  int k;

  for (int y = 0; y < height; ++y)
  {
    point_y = coords.y1 + (double)y * (coords.y2 - coords.y1) / (double)height;
    for (int x = 0; x < width; ++x)
    {
      point_x = coords.x1 + (double)x * (coords.x2 - coords.x1) / (double)width;

      if (precheck(point_x, point_y))
      {
        *(uint32_t *)(pixels_arr + y * surface->pitch + x * sizeof(uint32_t)) = palette[iterations];
        continue;
      }

      z_re = 0, z_im = 0;

      for (k = 0; k < iterations; ++k)
      {
        z_re = z_re * z_re - z_im * z_im + point_x;
        z_im = 2 * z_re * z_im + point_y;

        if (z_re * z_re + z_im * z_im > threshold * threshold)
          break;
      }
      *(uint32_t *)(pixels_arr + y * surface->pitch + x * sizeof(uint32_t)) = palette[k];
    }
  }

  SDL_UnlockSurface(surface);
  SDL_UpdateWindowSurface(win);
}

int apply_event_updates(rect *coords, double *delta_x, double *delta_y, int *quit)
{
  SDL_Event event;

  while (SDL_PollEvent(&event))
    switch (event.type)
    {
    case SDL_KEYDOWN:
      switch (event.key.keysym.sym)
      {
      case SDLK_LEFT:
        coords->x1 -= *delta_x;
        coords->x2 -= *delta_x;
        return 1;
      case SDLK_RIGHT:
        coords->x1 += *delta_x;
        coords->x2 += *delta_x;
	return 1;
      case SDLK_UP:
        coords->y1 -= *delta_y;
        coords->y2 -= *delta_y;
	return 1;
      case SDLK_DOWN:
        coords->y1 += *delta_y;
        coords->y2 += *delta_y;
	return 1;
      case SDLK_PAGEUP:
        coords->x1 += (coords->x2 - coords->x1) * 0.1 / 2;
        coords->x2 -= (coords->x2 - coords->x1) * 0.1 / 2;
        coords->y1 += (coords->y2 - coords->y1) * 0.1 / 2;
        coords->y2 -= (coords->y2 - coords->y1) * 0.1 / 2;
        *delta_x *= 0.9;
        *delta_y *= 0.9;
	return 1;
      case SDLK_PAGEDOWN:
        coords->x1 -= (coords->x2 - coords->x1) * 0.1 / 2;
        coords->x2 += (coords->x2 - coords->x1) * 0.1 / 2;
        coords->y1 -= (coords->y2 - coords->y1) * 0.1 / 2;
        coords->y2 += (coords->y2 - coords->y1) * 0.1 / 2;
        *delta_x /= 0.9;
        *delta_y /= 0.9;
        return 1;
      default:
        return 0;
      }
      break;
    case SDL_QUIT:
      *quit = 1;
      return 0;
    default:
      return 0;
    }
}

int run_render_loop()
{
  SDL_Init(SDL_INIT_EVERYTHING);
  SDL_Window *window = SDL_CreateWindow("Mandelbrot set",
                                        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                        width, height, SDL_WINDOW_SHOWN);

  SDL_Surface *surface = SDL_GetWindowSurface(window);
  SDL_ShowWindow(window);

  rect coords = (rect){-2.0, -2.0, 2.0, 2.0};

  double delta_x = 0.05, delta_y = 0.05;

  int quit = 0;
  int ticks_static = 0;

  while (!quit)
  {
    
    if (apply_event_updates(&coords, &delta_x, &delta_y, &quit))
    {
      ticks_static = 0;
      render(coords, window, surface, BASIC_ITER);
    }
    else
    {
      if (ticks_static % 5 == 0)
      {
        render(coords, window, surface, BASIC_ITER + ticks_static * 5);
      }
      if (ticks_static < 10000)
        ticks_static++;
    }
  }

  SDL_Quit();
  return 0;
}

int main(int argc, char **argv)
{
  // maybe parse command line

  return run_render_loop();
}
