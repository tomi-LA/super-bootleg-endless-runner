PROG = proj

SRCS = run.c \
       menu.c \
       game.c \
       player.c \
       world.c \
       sprite.c \
       utils.c \
       timer.c \
       KBC.c \
       keyboard.c \
       mouse.c \
       graphics.c \
       font.c \
       rtc.c

CFLAGS += -pedantic -Wall -Wextra -DPROJ \
          -I. \
          -Ilib/devices/kbc \
          -Ilib/devices/timer \
          -Ilib/devices/keyboard \
          -Ilib/devices/mouse \
          -Ilib/devices/graphics \
          -Ilib/devices/rtc \
          -Ilib/utils \
          -Isrc \
          -Isrc/menu \
          -Isrc/game \
          -Isrc/sprites \
          -Isrc/font

VPATH = src/menu:src/game:src/sprites:lib/utils:lib/devices/timer:lib/devices/kbc:lib/devices/keyboard:lib/devices/mouse:lib/devices/graphics:lib/devices/rtc:src/font

DPADD += ${LIBLCF}
LDADD += -llcf -lxpm -llm

.include <minix.lcom.mk>
