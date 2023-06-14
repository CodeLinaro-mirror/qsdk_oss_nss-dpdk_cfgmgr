/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <linux/netlink.h>
#include <linux/types.h>
#include <linux/version.h>
#include <net/genetlink.h>
#include <linux/if.h>
#include <linux/kernel.h>
#include <linux/module.h>

// #include "cfgmgr_public.h"
#include "cfgmgr_if.h"
#include "cfgmgr_k2u.h"

#define CFGMGR_FLAG_DPFE_ACTIVE		0x00000001

/*
 * If dynamic debug is enabled, use pr_debug.
 */
#if defined(CONFIG_DYNAMIC_DEBUG)
#define cfgmgr_error(s, ...) pr_debug("%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define cfgmgr_warn(s, ...) pr_debug("%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define cfgmgr_info(s, ...) pr_debug("%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define cfgmgr_trace(s, ...) pr_debug("%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#else

#if (CFGMGR_DEBUG_LEVEL < 1)
#define cfgmgr_error(s, ...)
#else
#define cfgmgr_error(s, ...) pr_error("%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#endif

/*
 * Statically compile messages at different levels, when dynamic debug is disabled.
 */
#if (CFGMGR_DEBUG_LEVEL < 2)
#define cfgmgr_warn(s, ...)
#else
#define cfgmgr_warn(s, ...) pr_warn("%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#endif

#if (CFGMGR_DEBUG_LEVEL < 3)
#define cfgmgr_info(s, ...)
#else
#define cfgmgr_info(s, ...) pr_notice("%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#endif

#if (CFGMGR_DEBUG_LEVEL < 4)
#define cfgmgr_trace(s, ...)
#define cfgmgr_assert(c, s, ...)
#else
#define cfgmgr_trace(s, ...) pr_info("%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define cfgmgr_assert(c, s, ...) if (!(c)) { printk(KERN_CRIT "%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__); BUG_ON(!(c)); }
#endif
#endif

#define cfgmgr_info_always(s, ...) pr_info("%s[%d]:" s, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define	CFGMGR_NL_MESSAGE_VERSION	1
#define CFGMGR_NL_FAMILY_VER		7281991
#define CFGMGR_NL_MCAST_GRP		"cfgmgr_mcast"
#define CFGMGR_NL_FAMILY_NAME		"cfgmgr_dpdk"

/*
 * enum cfgmgr_ret
 *	Config Manager return status
 */
typedef enum cfgmgr_ret {
	CFGMGR_RET_SUCCESS = 0,			/* Return success */
	CFGMGR_RET_ERROR,			/* Return success */
} cfgmgr_ret_t;

/*
 * cfgmgr_u2k_msg_type
 *	Message types for U2K and K2U communication.
 *
 * TODO: Make sure these Msg IDs are same in pp client and here.
 */
enum cfgmgr_u2k_msg_type {
	CFGMGR_U2K_MSG_TYPE_DPFE_INIT = 17,		/* Message to indicate PP Process has started */
	CFGMGR_U2K_MSG_TYPE_WIFI_INIT,		/* WIFI Message at the initialization */
	CFGMGR_U2K_MSG_TYPE_ACK,		/* ACK Message from Userspace to Kernel */

	/*
	 * Test messages
	 */
	CFGMGR_U2K_MSG_TYPE_TEST_MSG,		/* User to Kernel unicast test message */
	CFGMGR_U2K_MSG_TYPE_TEST_LOOPBACK,	/* User to Kernel unicast test message requesting response */

	CFGMGR_U2K_MSG_TYPE_MAX,		/* Maximum number of messages */
};

/*
 * cfgmgr_ctx
 *	Main structure for config manager
 */
struct cfgmgr_ctx {
	struct genl_family *family;
	struct ctl_table_header *cmc_header;	/* Sysctl */
	uint32_t flags;				/* Config Manager flags */
};

extern void *cfgmgr_get_data(struct sk_buff *skb);

extern void cfgmgr_deinit_sysctl(struct cfgmgr_ctx *cmc);
extern void cfgmgr_init_sysctl(struct cfgmgr_ctx *cmc);
extern void cfgmgr_msgdump(void *buf, int len, int nl_hdr_print, bool enable);
extern struct cfgmgr_ctx cmc_ctx;