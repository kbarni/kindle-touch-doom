################################################################
#
# $Id:$
#
# $Log:$
#

ifeq ($(V),1)
	VB=''
else
	VB=@
endif

# Set CC to arm-kindlepw2-linux-gnueabi-gcc or arm-kindlehf-linux-gnueabihf-gcc depending on which is available
ifeq (,$(shell command -v arm-kindlehf-linux-gnueabihf-gcc 2>/dev/null))
	CC=arm-kindlepw2-linux-gnueabi-gcc
else
	CC=arm-kindlehf-linux-gnueabihf-gcc
endif
CFLAGS+=-Os
LDFLAGS+=-Wl,--gc-sections
CFLAGS+=-Wall -DNORMALUNIX -DLINUX -DSNDSERV -D_DEFAULT_SOURCE -DKINDLE -DFEATURE_SOUND # -DUSEASM
# -lpthread for the sound mixer thread, -ldl to load GStreamer at runtime
LIBS+=-lm -lc -lX11 -lpthread -ldl

# subdirectory for objects
OBJDIR=build_kindle
OUTPUT=doomgeneric_kindle

SRC_DOOM = dummy.o am_map.o doomdef.o doomstat.o dstrings.o d_event.o d_items.o d_iwad.o d_loop.o d_main.o d_mode.o d_net.o f_finale.o f_wipe.o g_game.o hu_lib.o hu_stuff.o info.o i_cdmus.o i_endoom.o i_joystick.o i_scale.o i_sound.o i_system.o i_timer.o memio.o m_argv.o m_bbox.o m_cheat.o m_config.o m_controls.o m_fixed.o m_menu.o m_misc.o m_random.o p_ceilng.o p_doors.o p_enemy.o p_floor.o p_inter.o p_lights.o p_map.o p_maputl.o p_mobj.o p_plats.o p_pspr.o p_saveg.o p_setup.o p_sight.o p_spec.o p_switch.o p_telept.o p_tick.o p_user.o r_bsp.o r_data.o r_draw.o r_main.o r_plane.o r_segs.o r_sky.o r_things.o sha1.o sounds.o statdump.o st_lib.o st_stuff.o s_sound.o tables.o v_video.o wi_stuff.o w_checksum.o w_file.o w_main.o w_wad.o z_zone.o w_file_stdc.o i_input.o i_video.o i_gstsound.o i_sf2music.o mus2mid.o gmplay.o doomgeneric.o doomgeneric_xlib.o
# Use = (lazy) so OBJDIR can be overridden by target-specific variables
OBJS = $(addprefix $(OBJDIR)/, $(SRC_DOOM))

all:	 $(OUTPUT)

grayscale: CFLAGS += -DGRAYSCALE
grayscale: OUTPUT = doomgeneric_kindle_gray
grayscale: $(OUTPUT)

clean:
	rm -rf $(OBJDIR)
	rm -f $(OUTPUT)
	rm -f $(OUTPUT).gdb
	rm -f $(OUTPUT).map

$(OUTPUT):	$(OBJS)
	@echo [Linking $@]
	$(VB)$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) \
	-o $(OUTPUT) $(LIBS) -Wl,-Map,$(OUTPUT).map
	@echo [Size]
	-$(CROSS_COMPILE)size $(OUTPUT)

$(OBJS): | $(OBJDIR)

$(OBJDIR):
	mkdir -p $(OBJDIR)

# The soundfont synthesiser is the one hot spot in this port: build it for
# speed rather than for size like the rest.

$(OBJDIR)/i_sf2music.o: CFLAGS+=-O2 -ffast-math

$(OBJDIR)/%.o:	%.c
	@echo [Compiling $<]
	$(VB)$(CC) $(CFLAGS) -c $< -o $@

print:
	@echo OBJS: $(OBJS)

