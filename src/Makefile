#
# Makefile for the config manager
#
ccflags-y := -I$(obj)/../exports -I$(obj)/..

obj-m += qca-nss-dpdk-cfgmgr.o
qca-nss-dpdk-cfgmgr-objs := cfgmgr.o
qca-nss-dpdk-cfgmgr-objs += cfgmgr_k2u.o
qca-nss-dpdk-cfgmgr-objs += cfgmgr_test.o

ccflags-y += -DCFGMGR_DEBUG_LEVEL=4

