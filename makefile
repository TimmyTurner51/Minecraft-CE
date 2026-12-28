NAME = MCCE
DESCRIPTION = "Minecraft CE 0.9.0-dev.1"
ICON = icon.png
COMPRESSED = YES
ARCHIVED = NO
CFLAGS = -Wall -Wextra -Oz
LTO = NO
include $(shell cedev-config --makefile)
