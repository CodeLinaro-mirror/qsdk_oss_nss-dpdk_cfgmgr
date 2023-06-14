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
 * config manager kernel netlink module
 */

//#include <linux/of.h>
#include "cfgmgr.h"
#include "cfgmgr_test.h"

struct cfgmgr_ctx cmc_ctx;

#if (CFGMGR_DEBUG_LEVEL == 4)
/*
 * cfgmgr_msgdump
 *	Dump Config Manager Netlink message sent.
 *
 * Dump the message going per header ony by one.
 * 1. NLHDR, 2. GENLHDR, 3. Generic data after this.
 */
void cfgmgr_msgdump(void *buf, int len, int nl_hdr_print, bool enable)
{
	char *p = NULL;
	int ln;

	if (!enable) {
		return;
	}

	/*
	 * Print header wise info of the netlink message.
	 */
	printk("Print the netlink Message at buf %px, len %d\n", buf, len);
	if (nl_hdr_print) {
		struct nlmsghdr *nlh = buf;
		struct genlmsghdr *gnlh = NULL;
		printk("NL Header:\n");
		if (len >= NLMSG_HDRLEN) {
			printk("\tLen: %x\n\tType: %x\n\tFlags: %x\n\tSequence Number: %x\n\tPID: %x\n\n",
				nlh->nlmsg_len, nlh->nlmsg_type, nlh->nlmsg_flags, nlh->nlmsg_seq, nlh->nlmsg_pid);
		}

		gnlh = nlmsg_data(nlh);
		printk("GENL Header:\n");
		if (len >= GENL_HDRLEN) {
			printk("\tCmd: %x\n\tVersion: %x\n\n", gnlh->cmd, gnlh->version);
		}

	}

	ln = len >> 4;
	p = buf;
	printk("Data:\n");
	while (ln--) {
		printk("%3d: %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n", ln,
			p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9], p[10], p[11], p[12], p[13], p[14], p[15]);
		p += 16;
	}

	printk("\n");
	ln = len >> 4;
	p = buf;
	while (ln--) {
		printk("%3d: %c %c %c %c %c %c %c %c %c %c %c %c %c %c %c %c\n", ln,
			p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9], p[10], p[11], p[12], p[13], p[14], p[15]);
		p += 16;
	}
}
#else
void cfgmgr_msgdump(void *buf, int len, int nl_hdr_print, bool enable)
{
}
#endif

/*
 * cfgmgr_cmnmsg_get_len()
 *	Get the common message
 */
int cfgmgr_cmnmsg_get_len(struct cfgmgr_cmn_msg *cm_cmn)
{
	return cm_cmn->msg_len;
}

/*
 * cfgmgr_cmnmsg_get_type()
 *	Get the common message
 */
int cfgmgr_cmnmsg_get_type(struct cfgmgr_cmn_msg *cm_cmn)
{
	return cm_cmn->msg_type;
}

/*
 * nss_nl_get_data()
 *	Returns start of payload data
 */
void *cfgmgr_get_data(struct sk_buff *skb)
{
	return genlmsg_data(NLMSG_DATA(skb->data));
}

/*
 * cfgmgr_copy_msg()
 *	copy a existing NETLINK message into a new one
 *
 * NOTE: this returns the new SKB/message
 */
struct sk_buff *cfgmgr_copy_msg(struct sk_buff *orig)
{
	struct sk_buff *copy;
	struct cfgmgr_cmn_msg *cm_cmn;

	cm_cmn = cfgmgr_get_data(orig);

	copy = skb_copy(orig, GFP_KERNEL);
	if (!copy) {
		cfgmgr_error("%px: pid %d, unable to copy incoming message of len(%d)\n", cm_cmn, cm_cmn->pid, orig->len);
		return NULL;
	}

	return copy;
}

/*
 * cfgmgr_u2k_get_msg()
 *      verifies and returns the message header
 */
struct cfgmgr_cmn_msg *cfgmgr_u2k_get_msg(struct cfgmgr_ctx *cmc, struct genl_family *family, struct genl_info *info, uint16_t cmd)
{
	struct cfgmgr_cmn_msg *cmn;
	uint32_t pid;

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,7,0))
	pid =  info->snd_pid;
#else
	pid =  info->snd_portid;
#endif
	/*
	 * validate the common message header version & magic
	 */
	cmn = info->userhdr;
	if (cmn->version != CFGMGR_NL_MESSAGE_VERSION || family->version != CFGMGR_NL_FAMILY_VER) {
		cfgmgr_error("%u, %s: version mismatch %d (%d)\n", pid, family->name, family->version, cmn->version);
		return NULL;
	}

	if (cfgmgr_cmnmsg_get_type(cmn) != cmd) {
		cfgmgr_error("%px: Received invalid message type %d\n", cmc, cfgmgr_cmnmsg_get_type(cmn));
		return NULL;
	}

	cmn->pid = pid;
	cmn->sock_data = (dpdk_ptr_t)genl_info_net(info);

	cfgmgr_info_always("%px: Common message: pid: %u, version %u, length %u, msg_type %d\n",
				cmc, cmn->pid, cmn->version, cmn->msg_len, cmn->msg_type);
	return cmn;
}

/*
 * cfgmgr_u2k_wifi_init()
 *	WIFI Probe init.
 */
static int cfgmgr_u2k_wifi_init(struct sk_buff *skb, struct genl_info *info)
{
	return 0;
}

/*
 * cfgmgr_u2k_ops_init()
 *	This message is sent at the
 *
 * Note: This message is sent at the initialization of the PPE clients.
 * This means the DPFE application is active and Kernel side interactions
 * with the userspace driver can happen.
 */
static int cfgmgr_u2k_ops_init(struct sk_buff *skb, struct genl_info *info)
{
	struct cfgmgr_ctx *cmc = &cmc_ctx;
	struct cfgmgr_cmn_msg *cmn;

	/*
	 * extract the message payload
	 */
	cmn = cfgmgr_u2k_get_msg(cmc, cmc->family, info, CFGMGR_U2K_MSG_TYPE_DPFE_INIT);
	if (!cmn) {
		cfgmgr_error("%px: Unable to get the message due to errors.\n", cmc);
		return -EINVAL;
	}

	cfgmgr_msgdump(cmn, sizeof(struct cfgmgr_test_msg), false, false);
	return 0;
}

/*
 * cfgmgr_u2k_ops_test()
 *	Receive a routing handling request message.
 */
static int cfgmgr_u2k_ops_test(struct sk_buff *skb, struct genl_info *info)
{
	struct cfgmgr_ctx *cmc = &cmc_ctx;
	struct cfgmgr_cmn_msg *cmn;
	struct cfgmgr_test_msg *test_msg;

	/*
	 * extract the message payload
	 */
	cmn = cfgmgr_u2k_get_msg(cmc, cmc->family, info, CFGMGR_U2K_MSG_TYPE_TEST_MSG);
	if (!cmn) {
		cfgmgr_error("msg is not CFGMGR_U2K_MSG_TYPE_TEST_MSG\n");
		return -EINVAL;
	}

	/*
	 * Message validation required before accepting the configuration
	 */
	test_msg = container_of(cmn, struct cfgmgr_test_msg, ccm);

	cfgmgr_info_always("%px: Received a test message: rnd_id_1 %x, rnd_id_2 %x, rnd_id_3 %x\n",
				cmc, test_msg->rnd_id_1, test_msg->rnd_id_2, test_msg->rnd_id_3);

	cfgmgr_msgdump(cmn, sizeof(struct cfgmgr_test_msg), false, false);
	return 0;
}

/*
 * cfgmgr_u2k_ops_test()
 *	Receive a routing handling request message.
 */
static int cfgmgr_u2k_ops_test_loopback(struct sk_buff *skb, struct genl_info *info)
{
	struct cfgmgr_ctx *cmc = &cmc_ctx;
	struct cfgmgr_cmn_msg *cmn;
	struct cfgmgr_send_info send_info;
	struct cfgmgr_test_msg *test_msg;

	/*
	 * extract the message payload
	 */
	cmn = cfgmgr_u2k_get_msg(cmc, cmc->family, info, CFGMGR_U2K_MSG_TYPE_TEST_LOOPBACK);
	if (!cmn) {
		cfgmgr_error("msg is not CFGMGR_U2K_MSG_TYPE_TEST_MSG\n");
		return -EINVAL;
	}

	/*
	 * Message validation required before accepting the configuration
	 */
	test_msg = container_of(cmn, struct cfgmgr_test_msg, ccm);

	cfgmgr_info_always("%px: Received a test message: rnd_id_1 %x, rnd_id_2 %x, rnd_id_3 %x\n",
				cmc, test_msg->rnd_id_1, test_msg->rnd_id_2, test_msg->rnd_id_3);

	cfgmgr_msgdump(cmn, sizeof(struct cfgmgr_test_msg), false, false);

	send_info.flags |= CFGMGR_K2U_SEND_INFO_RESPONSE;
	send_info.resp_sock_data = cmn->sock_data;
	send_info.pid = cmn->pid;
	return cfgmgr_send_test_msg(&send_info);
}

/*
 * multicast group for sending message status & events
 */
static const struct genl_multicast_group cfgmgr_nl_mcgrp[] = {
	{
		.name = CFGMGR_NL_MCAST_GRP
	},
};

/*
 * cfgmgr_nl_ops
 *	Netlink ops (cmd and callback) for different messages
 */
static struct genl_ops cfgmgr_nl_ops[] = {
	{.cmd = CFGMGR_U2K_MSG_TYPE_DPFE_INIT, .doit = cfgmgr_u2k_ops_init, },
	{.cmd = CFGMGR_U2K_MSG_TYPE_WIFI_INIT, .doit = cfgmgr_u2k_wifi_init, },
	{.cmd = CFGMGR_U2K_MSG_TYPE_TEST_MSG, .doit = cfgmgr_u2k_ops_test, },
	{.cmd = CFGMGR_U2K_MSG_TYPE_TEST_LOOPBACK, .doit = cfgmgr_u2k_ops_test_loopback, },
};

static struct genl_family cfgmgr_nl_family = {
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(4, 9, 0))
	.id = GENL_ID_GENERATE,				/* Auto generate ID */
#endif

	.name = CFGMGR_NL_FAMILY_NAME,			/* family name string */
	.hdrsize = 0,					/* Hdr size is 0 since no common header is needed. */
	.version = CFGMGR_NL_FAMILY_VER,
	// .maxattr = CFGMGR_U2K_MSG_TYPE_MAX,		/* maximum message types supported */
	.netnsok = true,
	.pre_doit = NULL,
	.post_doit = NULL,
	.ops = cfgmgr_nl_ops,				/* Netlink ops */
	.n_ops = ARRAY_SIZE(cfgmgr_nl_ops),		/* Number of ops */
	.mcgrps = cfgmgr_nl_mcgrp,
	.n_mcgrps = ARRAY_SIZE(cfgmgr_nl_mcgrp)
};

/*
 * cfgmgr_init()
 *	Config Manager module init.
 */
static int __init cfgmgr_init(void)
{
	int ret;
	struct cfgmgr_ctx *cmc = &cmc_ctx;

	cmc->family = &cfgmgr_nl_family;

	/*
	 * Register netlink family
	 */
	ret = genl_register_family(cmc->family);
	if (ret) {
		cfgmgr_error("Unable to register DPDK family, err %d\n", ret);
		return ret;
	}

	cfgmgr_init_sysctl(cmc);

	cfgmgr_info_always("Register netlink family %s ver %d, family id %d, family hdrsize %d\n",
				cfgmgr_nl_family.name,
				cfgmgr_nl_family.version,
				cfgmgr_nl_family.id,
				cfgmgr_nl_family.hdrsize);
	cfgmgr_info_always("Config Manager module loaded\n");

	return 0;
}

/*
 * cfgmgr_exit()
 *	Config Manager module exit.
 */
static void __exit cfgmgr_exit(void)
{
	int ret;
	struct cfgmgr_ctx *cmc = &cmc_ctx;

	cfgmgr_deinit_sysctl(cmc);

	/*
	 * Unregister the netlink family
	 */
	ret = genl_unregister_family(cmc->family);
	if (ret) {
		cfgmgr_info_always("Unable to unregister DPDK NETLINK family\n");
	}

#ifdef CM_POST_RT
	pp_dpdk_post_rt_exit(&init_net);
#endif

	cfgmgr_info_always("Netlink family unregister %s ver %d\n", cfgmgr_nl_family.name, cfgmgr_nl_family.version);
	cfgmgr_info_always("Config manager module unloaded\n");
}

module_init(cfgmgr_init);
module_exit(cfgmgr_exit);

MODULE_DESCRIPTION("PP NETLINK");
MODULE_LICENSE("Dual BSD/GPL");
