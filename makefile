NAME = MCRAY2
DESCRIPTION = "MC3D / Grid renderer"
ICON = icon.png
COMPRESSED = YES
ARCHIVED = NO
CFLAGS = -Wall -Wextra -Oz
LTO = NO
include $(shell cedev-config --makefile)
