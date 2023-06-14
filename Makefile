#
# Makefile for the config manager
#
ccflags-y := -I$(obj) -I$(obj)/..
ccflags-y += -Wall -Werror

obj-y += src/
obj ?= .