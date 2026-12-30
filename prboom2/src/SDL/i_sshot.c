/* Emacs style mode select   -*- C -*-
 *-----------------------------------------------------------------------------
 *
 *
 *  PrBoom: a Doom port merged with LxDoom and LSDLDoom
 *  based on BOOM, a modified and improved DOOM engine
 *  Copyright (C) 1999 by
 *  id Software, Chi Hoang, Lee Killough, Jim Flynn, Rand Phares, Ty Halderman
 *  Copyright (C) 1999-2006 by
 *  Jess Haas, Nicolas Kalkhof, Colin Phipps, Florian Schulze
 *  Copyright 2005, 2006 by
 *  Florian Schulze, Colin Phipps, Neil Stevens, Andrey Budko
 *
 *  This program is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU General Public License
 *  as published by the Free Software Foundation; either version 2
 *  of the License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA
 *  02111-1307, USA.
 *
 * DESCRIPTION:
 *  Screenshot functions, moved out of i_video.c
 *
 *-----------------------------------------------------------------------------
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdlib.h>

#include <SDL3/SDL.h>

#include "doomstat.h"
#include "doomdef.h"
#include "doomtype.h"
#include "v_video.h"
#include "i_video.h"
#include "z_zone.h"
#include "lprintf.h"

#include "dsda/gl/render_scale.h"

int renderW;
int renderH;

void I_UpdateRenderSize(void)
{
  if (!sdl_renderer || !SDL_GetCurrentRenderOutputSize(sdl_renderer, &renderW, &renderH))
  {
    renderW = renderer_rect.w;
    renderH = renderer_rect.h;
  }
}

//
// I_ScreenShot // Modified to work with SDL2 resizeable window and fullscreen desktop - DTIED
//

int I_ScreenShot(const char *fname)
{
  int result = -1;
  unsigned char *pixels = I_GrabScreen();
  SDL_Surface *screenshot = NULL;

  if (pixels)
  {
    screenshot = SDL_CreateSurfaceFrom(renderW, renderH,
                               SDL_PIXELFORMAT_RGB24,
                                      pixels, renderW * 3);
  }

  if (screenshot)
  {
    result = SDL_SavePNG(screenshot, fname);
    SDL_DestroySurface(screenshot);
  }
  return result;
}

static SDL_Surface *I_ReadFullRenderOutput(void)
{
  SDL_RendererLogicalPresentation presentation;
  SDL_Surface *readback = NULL;
  int logical_w, logical_h;

  SDL_GetRenderLogicalPresentation(sdl_renderer, &logical_w, &logical_h, &presentation);
  SDL_SetRenderLogicalPresentation(sdl_renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
  readback = SDL_RenderReadPixels(sdl_renderer, NULL);
  SDL_SetRenderLogicalPresentation(sdl_renderer, logical_w, logical_h, presentation);

  if (!readback)
  {
    lprintf(LO_ERROR, "SDL_RenderReadPixels: %s\n", SDL_GetError());
  }

  return readback;
}

// NSM
// returns current screen contents as RGB24 (raw)
// returned pointer should be freed when done
//
// Modified to work with SDL2 resizeable window and fullscreen desktop - DTIED
//

unsigned char *I_GrabScreen(void)
{
  static unsigned char *pixels = NULL;
  static int pixels_size = 0;
  SDL_Surface* readback = NULL;
  int size;

  I_UpdateRenderSize();

  if (V_IsOpenGLMode())
  {
    return gld_ReadScreen();
  }

  readback = I_ReadFullRenderOutput();
  if (!readback)
  {
    return NULL;
  }

  renderW = readback->w;
  renderH = readback->h;
  size = renderW * renderH * 3;
  if (!pixels || size > pixels_size)
  {
    pixels_size = size;
    pixels = (unsigned char*)Z_Realloc(pixels, size);
  }

  if (pixels && size)
  {
    static const SDL_PixelFormat dest_format = SDL_PIXELFORMAT_RGB24;
    if (!SDL_ConvertPixels(readback->w, readback->h,
                           readback->format, readback->pixels, readback->pitch,
                           dest_format, pixels, renderW * SDL_BYTESPERPIXEL(dest_format)))
    {
      lprintf(LO_ERROR, "I_GrabScreen: %s\n", SDL_GetError());
      SDL_DestroySurface(readback);
      return NULL;
    }
  }

  SDL_DestroySurface(readback);
  return pixels;
}
