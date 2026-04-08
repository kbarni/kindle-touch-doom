// The following code is based on geekmaster's kindle video player,
// https://www.mobileread.com/forums/showthread.php?t=177455
// the original copyright header can be seen below:

//====================================================
// gmplay 1.5a - geekmaster's kindle video player
// Copyright (C) 2012 by geekmaster, with MIT license:
// http://www.opensource.org/licenses/mit-license.php
//----------------------------------------------------
// Tested on DX,DXG,K3,K4main,K4diags,K5main,K5diags.
//---------------------------------------------------- 

#include "gmplay.h"

//----- gmlib global vars -----
u8 *fb0 = NULL; // framebuffer pointer
int fdFB = 0;   // fb0 file descriptor
int teu = 0;    // eink update time
u32 fs = 0;     // fb0 stride
u32 MX = 0;     // xres (visible)
u32 MY = 0;     // yres (visible)
u32 VY = 0;     // (VY>MY): mxcfb driver
u8 ppb = 0;     // pixels per byte
u32 fc = 0;     // frame counter

#ifdef X_PC
static Display *s_Display = NULL;
static Window s_Window = 0;
static GC s_Gc = 0;
static XImage *s_Image = NULL;

static unsigned char *colorFb = NULL;
#endif

// The following function is based on geekmaster's kindle video transcoder,
// https://www.mobileread.com/forums/showthread.php?p=2074379#post2074379
// the original copyright header can be seen below:

u8 dither_table[8][8];
u8 grey_to_norm[256];

void gm_init_tables(void) {
  int x, y, grey;
  for (y = 0; y < 8; y++) {
    for (x = 0; x < 8; x++) {
      int o = x ^ y;
      dither_table[y][x] = (y >> 2 & 1 | o >> 1 & 2 | y << 1 & 4 | o << 2 & 8 |
                            y << 4 & 16 | o << 5 & 32);
    }
  }

  // Contrast enhancement:
  // Map [BLACK_POINT, WHITE_POINT] to [0, 63] for the dither threshold.
  const int BLACK_POINT = 0; // Anything below this is pure black
  const int WHITE_POINT = 210; // Anything above this is pure white
  for (grey = 0; grey < 256; grey++) {
    int v = (grey - BLACK_POINT) * 63 / (WHITE_POINT - BLACK_POINT);
    if (v < 0)
      v = 0;
    if (v > 63)
      v = 63;
    grey_to_norm[grey] = (u8)v;
  }
}

void gm_show_fb(unsigned char *frame) {
  unsigned int x, y, xi, yi;
  u8 grey;

  gmlib(GMLIB_VSYNC);

  // Optimized single-pass rendering:
  // yi/xi are indices into the source 'frame' (which is RENDER_RESX x
  // RENDER_RESY). x/y are indices into the Kindle framebuffer 'fb0' (MX x MY).
  // This loop order ensures linear reads from source RAM for cache efficiency.
  for (yi = 0; yi < MX; yi++) {
    x = (MX - 1) - yi;
    for (xi = 0; xi < MY; xi++) {
      y = xi;
      grey = frame[yi * MY + xi];
#ifdef GRAYSCALE
      // Quantize 0-255 to 16 levels (0x00, 0x11, ..., 0xFF) for the e-ink
      // display's native 4-bit grayscale. GC16 waveform mode handles the rest.
      fb0[y * fs + x] = (grey >> 4) * 17;
#else
      // Ordered dither to pure B&W for fast DU waveform mode.
      fb0[y * fs + x] = (dither_table[y & 7][x & 7] < grey_to_norm[grey]) ? 255 : 0;
#endif
    }
  }

  fc++;
  gmlib(GMLIB_UPDATE);
}

//====================================
// gmlib - geekmaster function library
// op (init, update, vsync, close)
//------------------------------------
int gmlib(int op) {
  static struct update_area_t ua = {0, 0, 0, 0, 21, NULL};
  static struct mxcfb_update_data ur = {
      {0, 0, 0, 0}, WAVEFORM_MODE, 0, 1, 0x1001, 0, {0, 0, 0, {0, 0, 0, 0}}};
  static struct mxcfb_update_data51 ur51 = {
      {0, 0, 0, 0}, WAVEFORM_MODE, 0, 1, 0, 0, 0x1001, 0, {0, 0, 0, {0, 0, 0, 0}}};
  static int eupcode;
  static void *eupdata = NULL;
  struct fb_var_screeninfo screeninfo;
  if (GMLIB_INIT == op) {
    #ifdef X_PC
    MX = 1200;
    MY = 1600;
    ppb = 1;
    fs = MX + 8;
    fb0 = malloc(MX * MY);
    colorFb = malloc(MX * MY * 4);
    initWindow();
    #else
    teu = getmsec();
    fdFB = open("/dev/fb0", O_RDWR);
    ioctl(fdFB, FBIOGET_VSCREENINFO, &screeninfo);
    ppb = 8 / screeninfo.bits_per_pixel;
    fs = screeninfo.xres_virtual / ppb;
    VY = screeninfo.yres_virtual;
    MX = screeninfo.xres;
    MY = screeninfo.yres;
    ua.x2 = MX;
    ua.y2 = MY;
    ur.update_region.width = MX;
    ur.update_region.height = MY;
    ur51.update_region.width = MX;
    ur51.update_region.height = MY;
    fb0 = (u8 *)mmap(0, MY * fs, PROT_READ | PROT_WRITE, MAP_SHARED, fdFB,
                     0); // map fb0
    if (VY > MY) {
      eupcode = EU50;
      eupdata = &ur;
      ur.update_mode = 0;
      if (ioctl(fdFB, eupcode, eupdata) < 0) {
        eupcode = EU51;
        eupdata = &ur51;
      }
    } else {
      eupcode = EU3;
      eupdata = &ua;
    }
    system("eips -f -c;eips -c");
    sleep(1);
    #endif
  } else if (GMLIB_UPDATE == op) {
    #ifdef X_PC
    showFrame();
    #else
    if (ioctl(fdFB, eupcode, eupdata) < 0) {
      system("eips ''"); // 5.1.0 fallback
    }
    #endif
  } else if (GMLIB_VSYNC == op) {
    #ifdef X_PC
    #else
    while (teu > getmsec()) {
      usleep(1000); // fb0 busy
    }
    #endif
  } else if (GMLIB_CLOSE == op) {
    #ifdef X_PC
    free(fb0);
    free(colorFb);
    XCloseDisplay(s_Display);
    #else
    gmlib(GMLIB_UPDATE);
    sleep(1); // last screen
    system("eips -f -c;eips -c");
    munmap(fb0, MY * fs);
    close(fdFB);
    #endif
    } else {
    return -1;
    }
    return 0;
    }
    //====================================
    // getmsec - get msec since first call
    // (tick counter wraps every 12 days)
    //------------------------------------
    int getmsec(void) {
    int tc;
    static int ts = 0;
    struct timeval tv;
    gettimeofday(&tv, NULL);
    tc = tv.tv_usec / 1000 + 1000 * (0xFFFFF & tv.tv_sec);
    if (0 == ts)
    ts = tc;
    return tc - ts;
    }