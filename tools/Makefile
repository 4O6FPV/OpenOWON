# Host-side UI preview. No hardware, no PlatformIO.
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c11
UI_INC = -I../lib/ui -I../lib/fmt -I../lib/math
UI_SRC = ../lib/ui/ui.c ../lib/fmt/fmt.c ../lib/math/mathf.c
all: ../build/uidump
	@mkdir -p ../build && cd .. && ./build/uidump
../build/uidump: uidump.c ../lib/ui/ui.c ../lib/ui/ui.h ../lib/ui/label_font.h ../lib/ui/stock_fonts.h
	@mkdir -p ../build
	$(CC) $(CFLAGS) $(UI_INC) uidump.c $(UI_SRC) -lm -o $@
# The whole meter on the host: app + simulated HY3131 + simulated panel.
SIM_SRC = meter-sim.c ../lib/app/app.c ../lib/app/alarm.c ../lib/app/acquire.c ../lib/app/readout.c ../lib/app/sound.c ../lib/app/ucal.c \
          ../lib/app/settings.c ../lib/app/menu.c ../lib/app/uivalue.c ../lib/app/panel.c ../lib/app/app_scpi.c ../lib/app/clock.c ../lib/app/power.c ../lib/app/link.c ../lib/app/setreg.c ../lib/app/wifipage.c ../lib/scpi/scpi.c \
          ../lib/store/store.c ../lib/datalog/datalog.c ../lib/savelist/savelist.c ../lib/sim/sim_flash.c \
          ../lib/sim/sim_board.c ../lib/sim/sim_hy3131.c ../lib/sim/sim_lcd.c \
          ../lib/measure/meas.c ../lib/measure/meas_temp.c ../lib/ui/ui.c \
          ../lib/afe/hy3131.c ../lib/display/lcd.c ../lib/fmt/fmt.c ../lib/math/mathf.c
SIM_INC = -I../lib/app -I../lib/sim -I../lib/store -I../lib/datalog -I../lib/savelist -I../lib/scpi -I../lib/measure -I../lib/ui -I../lib/afe -I../lib/display -I../lib/fmt -I../lib/math
../build/meter-sim: $(SIM_SRC) $(wildcard ../lib/*/*.h)
	@mkdir -p ../build
	$(CC) $(CFLAGS) $(SIM_INC) $(SIM_SRC) -lm -o $@
../build/meter-pipe: meter-pipe.c $(filter-out meter-sim.c,$(SIM_SRC)) $(wildcard ../lib/*/*.h)
	@mkdir -p ../build
	$(CC) $(CFLAGS) $(SIM_INC) meter-pipe.c $(filter-out meter-sim.c,$(SIM_SRC)) -lm -o $@
pipe: ../build/meter-pipe
sim: ../build/meter-sim
clean:
	rm -f ../build/uidump ../build/meter-sim ../build/meter-pipe ../build/ui-*.bmp ../build/sim-*.bmp
.PHONY: all sim pipe clean
