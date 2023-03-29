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

#include <linux/if.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/netlink.h>
//#include <linux/of.h>
#include <linux/types.h>
#include <linux/version.h>
#include <net/genetlink.h>

#include "cm-rt.h"

#define	PP_KNL_DEBUG
#ifdef	PP_KNL_DEBUG
#define pp_dpdk_debug(fmt, info...)	printk(KERN_DEBUG fmt, ##info)
#else
#define pp_dpdk_debug(fmt, info...)
#endif
#define pp_dpdk_error(fmt, info...)	printk(KERN_ERR fmt, ##info)
#define pp_nl_info_always	printk

static int dbg_lvl;

#ifdef	PP_KNL_DEBUG
static void hexdump(void *buf, int len)
{
	char *p = buf;
	int ln = len >> 3;
	if (dbg_lvl < 3)
		return;

	printk("KBuf %px len %d\n", buf, len);
	while (ln--) {
		printk("%3d: %02x %02x %02x %02x %02x %02x %02x %02x\n", ln,
			p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
		p += 8;
	}
}
#else
#define	hexdump(buf, len)
#endif

/*
 * pp_nl_create_new_msg()
 *	allocate NETLINK message with a genetic header
 *
 * NOTE: this returns the SKB/message
 */
struct sk_buff *pp_nl_create_new_msg(struct genl_family *family, uint8_t cmd, int pid)
{
	struct sk_buff *skb;
	struct pp_nlcmn *cm;
	int len;

	/*
	 * aligned length
	 */
	len = nla_total_size(family->hdrsize);

	/*
	 * allocate NL message
	 */
	skb = genlmsg_new(len, GFP_ATOMIC);
	if (!skb) {
		pp_dpdk_error("%s: unable to allocate notifier SKB\n", family->name);
		return NULL;
	}

	/*
	 * append the generic message header
	 */
	cm = genlmsg_put(skb, pid, 0 /*seq*/, family, 0 /*flags*/, cmd);
	if (!cm) {
		pp_dpdk_error("%s: no space to put generic header\n", family->name);
		nlmsg_free(skb);
		return NULL;
	}

	/*
	 * Kernel PID=0
	 */
	cm->pid = 0;

	return skb;
}

/*
 * pp_nl_get_msg()
 *      verifies and returns the message header
 */
struct pp_nlcmn *pp_nl_get_msg(struct genl_family *family, struct genl_info *info, uint16_t cmd)
{
	struct pp_nlcmn *cm;
	uint32_t pid;

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,7,0))
	pid =  info->snd_pid;
#else
	pid =  info->snd_portid;
#endif
	/*
	 * validate the common message header version & magic
	 */
	cm = info->userhdr;
	pp_dpdk_debug("%s: nlh %px (gh %px cm %px) msglen %d\n", __func__,
			info->nlhdr, info->genlhdr, cm, info->nlhdr->nlmsg_len);

	if (cm->version != PP_KNL_MESSAGE_VERSION || family->version != PP_KNL_VER) {
		pp_dpdk_error("%u, %s: version mismatch %d (%d)\n", pid, family->name,
			family->version, cm->version);
		return NULL;
	}

	/*
	 * check if the message len arrived matches with expected len
	 */
	if (family->hdrsize != sizeof(struct pp_dpdk_rt_msg)) {
		pp_dpdk_error("%d, %s: invalid msg len %lu %d payload %d %d\n", pid, family->name,
			sizeof(*cm), family->hdrsize, cm->msg_len, info->nlhdr->nlmsg_len);
		return NULL;
	}

	cm->pid = pid;
	cm->net = genl_info_net(info);

	pp_dpdk_debug("%s: net %px (%ld) msglen %d hdrlen %d\n", __func__,
		cm->net, sizeof(cm->net), cm->msg_len, family->hdrsize);
	return cm;
}

/*
 * pp_nl_ack_to_user()
 *	allocate netlink skb and send ACK to user space
 * NULL ack means failure.
 */
static int pp_nl_ack_to_user(struct genl_family *gf, struct pp_nlcmn *nl_cm, char *ackmsg, int ack)
{
	struct pp_nlcmn *cm;
	struct pp_dpdk_rt_msg *pdr_msg;
	struct sk_buff *skb = pp_nl_create_new_msg(gf, KNL_MSG_ACK, nl_cm->pid);
	if (!skb) {
		pp_dpdk_error("OOM ack2usr\n");
		return -ENOMEM;
	}

	pdr_msg = genlmsg_data(NLMSG_DATA(skb->data));
	cm = &pdr_msg->pnc;
	memcpy(cm, nl_cm, sizeof(*cm));

	pdr_msg->ack = ack;
	pdr_msg->msg_id = ack > 0 ? 'A' : 'F';
	if (!ackmsg) {
		cm->msg_len = 0;
	} else {
		strlcpy(pdr_msg->devname, ackmsg, sizeof(pdr_msg->devname));
		cm->msg_len = strlen(pdr_msg->devname);
	}

	genlmsg_end(skb, pdr_msg);

	return genlmsg_unicast(cm->net, skb, cm->pid);
}

/*
 * pp_nl_msg_to_user()
 *	allocate netlink skb and send message to user space
 */
int pp_nl_msg_to_user(struct genl_family *gf, struct pp_nlcmn *nl_cm, char *dn)
{
	struct pp_nlcmn *cm;
	struct pp_dpdk_rt_msg *pdr_msg;
	struct sk_buff *skb = pp_nl_create_new_msg(gf, KNL_K2U_ROUTING_INFO, nl_cm->pid);
	if (!skb) {
		pp_dpdk_error("OOM msg2usr\n");
		return -ENOMEM;
	}

	pdr_msg = genlmsg_data(NLMSG_DATA(skb->data));
	cm = &pdr_msg->pnc;
	pp_dpdk_debug("init: skb %px data %px cm %px %d\n", skb, skb->data, cm, nl_cm->resv);
	pp_dpdk_debug("skb hd %px tail %d cm-sz %lu\n", skb->head, skb->tail, sizeof(*cm));

	if (dn) {
		pdr_msg->msg_id = 'm';
		pdr_msg->ack = 0;
		strlcpy(pdr_msg->devname, dn, sizeof(pdr_msg->devname));
		memcpy(cm, nl_cm, sizeof(*cm));
	} else
		memcpy(cm, nl_cm, sizeof(*pdr_msg));
	cm->msg_len = strlen(pdr_msg->devname);
	cm->version = PP_KNL_MESSAGE_VERSION;

	hexdump(skb->data, skb->tail + GENL_HDRLEN + NLMSG_HDRLEN);

	genlmsg_end(skb, pdr_msg);
	pp_dpdk_debug("skb Hd %px Tail %d\n", skb->head, skb->tail);

	/*
	 * require nl_sk = netlink_kernel_create(&init_net, NETLINK_DPDK, &cfg);
	 * init_net.genl_sock = nl_sk
	 * nf_register_net_hooks(&init_net, hooks, array_sizeof(hooks));
	 */
	if (likely(cm->resv != 'b'))
		return genlmsg_unicast(cm->net, skb, cm->pid);

	/*
	 * it likely sends previous skb with extra genlhdr prepended (nlmsg_type == USERSOCK)?
	 */
	return genlmsg_multicast(gf, skb, cm->pid, 0, GFP_ATOMIC);
}

#include "cm_post_rt.c"

static int pp_dpdk_ops_other(struct sk_buff *skb, struct genl_info *info);
static int pp_dpdk_ops_rt(struct sk_buff *skb, struct genl_info *info);
static int pp_dpdk_ops_setup(struct sk_buff *skb, struct genl_info *info);

/*
 * multicast group for sending message status & events
 */
static const struct genl_multicast_group pp_dpdk_nl_mcgrp[] = {
	{.name = PP_KNL_MCAST_GRP},
};

/*
 * operation table called by the generic netlink layer based on the command
 */
static struct genl_ops pp_dpdk_nl_ops[] = {
	{.cmd = KNL_U2ANY_MSG, .doit = pp_dpdk_ops_other,},
	{.cmd = KNL_U2K_ROUTING_RQST, .doit = pp_dpdk_ops_rt,},
	{.cmd = KNL_U2K_SETUP, .doit = pp_dpdk_ops_setup,},
};

static struct pp_nlcmn	pncmn;	/* for storing user pid */

static struct genl_family pp_dpdk_nl_family = {
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(4, 9, 0))
	.id = GENL_ID_GENERATE,			/* Auto generate ID */
#endif
	.name = PP_KNL_FAMILY,		/* family name string */
	.hdrsize = sizeof(struct pp_dpdk_rt_msg),	/* not hdr size but mesg size for this IPC */
	.version = PP_KNL_VER,
	.maxattr = KNL_MAX_MSGS,		/* maximum message types supported */
	.netnsok = true,
	.pre_doit = NULL,
	.post_doit = NULL,
	.ops = pp_dpdk_nl_ops,
	.n_ops = ARRAY_SIZE(pp_dpdk_nl_ops),
	.mcgrps = pp_dpdk_nl_mcgrp,
	.n_mcgrps = ARRAY_SIZE(pp_dpdk_nl_mcgrp)
};

/*
 * for requests other than setup and routing.
 */
static int pp_dpdk_ops_other(struct sk_buff *skb, struct genl_info *info)
{
	struct pp_dpdk_rt_msg *pdr_msg;
	struct pp_nlcmn *nl_cm;
	struct net *net;

	/*
	 * extract the message payload: == genlmsg_data(NLMSG_DATA(skb->data))
	 */
	nl_cm = pp_nl_get_msg(&pp_dpdk_nl_family, info, KNL_U2ANY_MSG);
	if (!nl_cm) {
		pp_dpdk_error("msg is not KNL_U2ANY_MSG\n");
		return -EINVAL;
	}

	pdr_msg = (struct pp_dpdk_rt_msg*)nl_cm;
	net = nl_cm->net;

	pp_nl_info_always("%px: received Specific req %x cm %px %px\n", net, pdr_msg->msg_id, nl_cm, info);
	// call handler to fulfil the task

	return pp_nl_ack_to_user(&pp_dpdk_nl_family, nl_cm, "ACK other", 0);
}

/*
 * handle routing request
 */
static int pp_dpdk_ops_rt(struct sk_buff *skb, struct genl_info *info)
{
	struct pp_dpdk_rt_msg *pdr_msg;
	struct pp_nlcmn *nl_cm;
	struct net *net;
	char *ackmsg;

	/*
	 * extract the message payload
	 */
	nl_cm = pp_nl_get_msg(&pp_dpdk_nl_family, info, KNL_U2K_ROUTING_RQST);
	if (!nl_cm) {
		pp_dpdk_error("msg is not KNL_U2K_ROUTING_RQST\n");
		return -EINVAL;
	}

	pdr_msg = (struct pp_dpdk_rt_msg*)nl_cm;
	net = nl_cm->net;
	pp_nl_info_always("%px: received RT req %s\n", net, pdr_msg->devname);

	// call to register a rt handler, so post rt can send info back to user space
	switch (pdr_msg->msg_id) {
	case CM_POST_RT_REG:
#ifdef	CM_POST_RT
		pdr_msg->ack = pp_dpdk_post_rt_init(net);
		ackmsg = "post_rt reg";
		break;
	case CM_POST_RT_UNREG:
		pp_dpdk_post_rt_exit(net);
		ackmsg = "post_rt exit";
		pdr_msg->ack = 1;
#endif
		break;
	default:
		ackmsg = "post_rt inval";
		pdr_msg->ack = -1;
	}

	return pp_nl_ack_to_user(&pp_dpdk_nl_family, nl_cm, ackmsg, pdr_msg->ack);
}

/*
 * Dummy: do nothing
 */
static void pp_dpdk_recv_msg(struct sk_buff *skb) {
	printk(KERN_INFO "Entering %s: %px %px\n", __FUNCTION__, init_net.genl_sock, init_net.rtnl);
}

/*
 * to set up commnication sock - not need to genl but just in case
 */
static int pp_dpdk_ops_setup(struct sk_buff *skb, struct genl_info *info)
{
	struct pp_nlcmn *nl_cm;
	struct net *net;
	char *ackmsg;
	int ack;

	//Linux 3.6 kernels changed netlink_kernel_create API again
	struct netlink_kernel_cfg cfg = {
		.input = pp_dpdk_recv_msg,
	};

	nl_cm = pp_nl_get_msg(&pp_dpdk_nl_family, info, KNL_U2K_SETUP);
	if (!nl_cm) {
		pp_dpdk_error("msg is not KNL_U2K_SETUP\n");
		return -EINVAL;
	}

	if (nl_cm->pid != pncmn.pid) {
		DEBUG_WARN("user pid changed from %d to %d\n", pncmn.pid, nl_cm->pid);
	}
	net = nl_cm->net;
	pncmn.net = net;
	pncmn.pid = nl_cm->pid;
	pncmn.family_id = nl_cm->family_id;

	pp_nl_info_always("%s: %px : skb %px %px info %px nl/u hdr %px %px cm %px\n", __func__,
			net, skb, skb->data, info, info->nlhdr, info->userhdr, nl_cm);
	hexdump(&pncmn, sizeof(pncmn));

	if (net->genl_sock) {
		pp_dpdk_debug("genl_sock already set %px\n", net->genl_sock);
		ackmsg = "already set";
		ack = 0;
	} else {
		net->genl_sock = netlink_kernel_create(net, nl_cm->family_id, &cfg);
		if (!net->genl_sock) {
			printk(KERN_ALERT "Error netlink_kernel_create %d.\n", nl_cm->family_id);
			return -EPROTOTYPE;
		}
		ackmsg = "new genl_sock";
		ack = 1;
	}

	pp_dpdk_debug("%s: net %px sk %px %px proto %d\n",__FUNCTION__, net, net->rtnl, net->genl_sock, nl_cm->family_id);

	return pp_nl_ack_to_user(&pp_dpdk_nl_family, nl_cm, ackmsg, ack);
}

/*
 * pp_dpdk_nl_init()
 *      nl handler init
 */
static int __init  pp_dpdk_nl_init(void)
{
	int error;

	/*
	 * register NETLINK ops with the family
	 */
	error = genl_register_family(&pp_dpdk_nl_family);
	if (error) {
		pp_nl_info_always("Error: unable to register DPDK family\n");
		return error;
	}
	pp_nl_info_always("Register %s ver %d\n", pp_dpdk_nl_family.name, pp_dpdk_nl_family.version);
	return 0;
}

/*
 * pp_dpdk_nl_exit()
 *	handler exit
 */
static void __exit pp_dpdk_nl_exit(void)
{
	int error;

	pp_nl_info_always("Exit PP netlink DPDK handler\n");

	/*
	 * unregister the ops family
	 */
	error = genl_unregister_family(&pp_dpdk_nl_family);
	if (error) {
		pp_nl_info_always("unable to unregister DPDK NETLINK family\n");
	}

#ifdef	CM_POST_RT
	pp_dpdk_post_rt_exit(&init_net);
#endif
}

module_init(pp_dpdk_nl_init);
module_exit(pp_dpdk_nl_exit);

struct pp_nlcmn *pp_get_userinfo(void)
{
	return	&pncmn;
}

struct genl_family *pp_get_nl_family(void)
{
	return	&pp_dpdk_nl_family;
}

MODULE_DESCRIPTION("PP NETLINK");
MODULE_LICENSE("Dual BSD/GPL");

module_param(dbg_lvl, int, 0);
MODULE_PARM_DESC(debug, "Enable debugging of cm-knl module");
