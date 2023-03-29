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

/*
 * config manager for setting up netlink channle, gettting routing info, and
 * configuring / managing routing tables.
 *
 * This file is shared between kenel and user space.
 */

#ifndef	__KERNEL__
#include <pthread.h>
#endif

/*
 * DPDK Netlink configuration parameter for IPC between kernel and user space
 */

#define PP_KNL_VER		202301
#define PP_KNL_MCAST_GRP	"pp_dkdp_nl_mc"	/* no use */
#define PP_KNL_FAMILY	"pp_dkdp_nl"	/* communication ID */

#define	PP_KNL_MESSAGE_VERSION	1

/**
 * @brief DPDK message types pp_nlcmn.msg_type (master command)
 */
enum pp_knl_message_types {
	KNL_MSG_ACK,
	KNL_K2U_ROUTING_INFO,	/**< kernel to user */
	KNL_U2K_ROUTING_RQST,	/**< user to kernel */
	KNL_U2U_ROUTING_TABLE,	/**< user to user */
	KNL_U2ANY_MSG,		/**< user to any */
	KNL_U2K_SETUP,		/**< user to kernel to setup netlink sock */
	KNL_MAX_MSGS,
};

/*
 * Notice: general netlink message
 */

/**
 * @brief Common message control header for each NSS netlink message
 */
struct pp_nlcmn {
	uint32_t pid;		/**< process ID for the message */
	uint16_t version;	/**< message version */
	uint16_t msg_len;	/**< *msg len */
	uint8_t msg_type;	/**< msg type */
	uint8_t resv;		/**< unused */
	uint16_t family_id;	/**< pass family id to kernel */
	uint32_t sk_fd;		/**< socket fd, used by kernel; or */
	void *net;		/**< socket info, used by kernel */
#ifdef	ALIGN2_16B
	void *dummy;	/**< make 32B size hdr */
#endif
};

/*
 * msg_id for pp_dpdk_xx_msg (sub commands)
 */
/**
 * @brief netlink channel setup
 */
enum cm_nl_setup {
	CM_NL_ERR = -1,
	CM_NL_NOACT,	/**< nothing to be done */
	CM_NL_SET,	/**< setup netlink chanel for PP_KNL_FAMILY */
	CM_NL_UNSET,	/**< unset netlink chanel for PP_KNL_FAMILY */
};

/**
 * @brief Post routing setup
 */
enum cm_port_rt_setup {
	CM_POST_RT_ERR = -1,
	CM_POST_RT_NOACT,	/**< nothing to be done */
	CM_POST_RT_REG,		/**< register post routing hook */
	CM_POST_RT_UNREG,	/**< unregister post routing hook */
};

/**
 * @brief basic DPDK message via netlink
 */
struct pp_dpdk_nl_msg {
	struct pp_nlcmn pnc;
	uint8_t msg_id;	/**< sub message ID */
	uint8_t	ctrl;
	char msg[22];
} __attribute__ ((aligned(sizeof(void*))));

/**
 * @brief DPDK routing message
 */
struct pp_dpdk_rt_msg {
	struct pp_nlcmn pnc;
	uint8_t msg_id;	/**< pp_dpdk_message_types */
	int8_t ack;	/**< 0 for msg; otherwise ACK (neg means unACK) */
	uint8_t tos;	/**< L3/L4 info */
	uint8_t proto;
	uint16_t sport;
	uint16_t dport;
	uint32_t sip;
	uint32_t dip;
	uint32_t mask;
	uint32_t resv;
	char devname[IFNAMSIZ];	/**< IF name */
} __attribute__ ((aligned(sizeof(void*))));

#define	PP_KNL_NL_MSG_SIZE	sizeof(struct pp_dpdk_nl_msg)
#define	PP_KNL_RT_MSG_SIZE	sizeof(struct pp_dpdk_rt_msg)

#ifdef	__KERNEL__

extern struct sk_buff *pp_nl_create_new_msg(struct genl_family *gf, uint8_t cmd, int pid);
extern int __net_init pp_dpdk_post_rt_init(struct net *net);
extern void __net_exit pp_dpdk_post_rt_exit(struct net *net);
extern struct pp_nlcmn *pp_get_userinfo(void);
extern struct genl_family *pp_get_nl_family(void);

#else

/**
 * @brief DPDK netlink context header for both kernel and user space
 */
struct pp_dpdk_nl_ctx {
	struct pp_dpdk_rt_msg *pdlm;	/**< common msg for IPC */
	const char *family_name; /**< set to genl_family.name */
	const char *group_name;	/**< for group IPC */
	void *msg;		/**< message pointer */

	uint32_t family_id;	/**< derived from genl_family.name */
	int32_t gid;		/**< group ID: pid is in pnc */
	uint32_t version;	/**< DPDK NL ID */

	/**<
	 * This is generic structure for all
	 * because kernel and user space have different struct content,
	 * each party convert to their own structure pointers.
	 */
	int s_fd;		/**< socket descriptor */
	pthread_t thr;		/**< for nl_cb */
	void *nl_sock;		/**< struct nl_sock */
	void *nl_cb;		/**< nl call back function allocated for nl_sock */
	void *arg;		/**< call back function argument */
	void *user;		/**< user speficic data if any */
};

extern int pp_post_rt_mgr_start(int flags, int dbg_lvl);

#endif
