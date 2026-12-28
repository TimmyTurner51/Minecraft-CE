NAME = MCCE
DESCRIPTION = "Minecraft CE Title preview"
ICON = icon.png
COMPRESSED = YES
ARCHIVED = NO
CFLAGS = -Wall -Wextra -Oz
LTO = NO
include $(shell cedev-config --makefile)
