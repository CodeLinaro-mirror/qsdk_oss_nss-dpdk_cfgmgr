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
#include <linux/debugfs.h>

#include "cfgmgr.h"
#include "cfgmgr_test.h"

uint32_t cfgmgr_send_msg = 0;

/*
 * cfgmgr_test_msg_init()
 *	Initialize a test message.
 */
void cfgmgr_test_msg_init(struct cfgmgr_test_msg *test_msg, uint32_t msg_type)
{
	cfgmgr_cmn_msg_init(&test_msg->ccm, CFGMGR_NL_MESSAGE_VERSION, sizeof(struct cfgmgr_test_msg), msg_type, NULL, NULL);

	test_msg->rnd_id_1 = CFGMGR_RAND_ID_1;
	test_msg->rnd_id_2 = CFGMGR_RAND_ID_2;
	test_msg->rnd_id_3 = CFGMGR_RAND_ID_3;
}

/*
 * cfgmgr_send_test_msg()
 *	Send a test message
 */
cfgmgr_ret_t cfgmgr_send_test_msg(struct cfgmgr_send_info *info)
{
	struct cfgmgr_ctx *cmc = &cmc_ctx;
	struct cfgmgr_test_msg test_msg;
	int ret = 0;

	cfgmgr_test_msg_init(&test_msg, CFGMGR_K2U_MSG_TYPE_TEST_MSG);

	ret = cfgmgr_k2u_msg_send(info, &test_msg, sizeof(struct cfgmgr_test_msg));
	if (ret) {
		cfgmgr_error("%px: Unable to send the message.\n", cmc);
		return CFGMGR_RET_ERROR;
	}

	cfgmgr_trace("%px: Message of type %d sent.\n", cmc, CFGMGR_K2U_MSG_TYPE_TEST_MSG);

	return CFGMGR_RET_SUCCESS;
}

/*
 * cfgmgr_send_test_loopback_msg()
 *	Send a test message
 */
cfgmgr_ret_t cfgmgr_send_test_loopback_msg(struct cfgmgr_send_info *info)
{
	struct cfgmgr_ctx *cmc = &cmc_ctx;
	struct cfgmgr_test_msg test_msg;
	int ret = 0;

	info->flags |= CFGMGR_K2U_SEND_INFO_MULTICAST;

	cfgmgr_test_msg_init(&test_msg, CFGMGR_K2U_MSG_TYPE_TEST_LOOPBACK);

	ret = cfgmgr_k2u_msg_send(info, &test_msg, sizeof(struct cfgmgr_test_msg));
	if (ret) {
		cfgmgr_error("%px: Unable to send the message.\n", cmc);
		return CFGMGR_RET_ERROR;
	}

	cfgmgr_trace("%px: Message of type %d sent.\n", cmc, CFGMGR_K2U_MSG_TYPE_TEST_LOOPBACK);

	return CFGMGR_RET_SUCCESS;
}

/*
 * cfgmgr_test_msg_callback()
 *	Send a test message to the Userspace.
 */
static int cfgmgr_test_msg_callback(struct ctl_table *table, int write,
		void __user *buffer, size_t *lenp, loff_t *ppos)
{
	struct cfgmgr_send_info info;
	int ret;

	ret = proc_dointvec(table, write, buffer, lenp, ppos);
	if (!write) {
		return ret;
	}

	/*
	 * Send a cfgmgr basic message.
	 */
	if (cfgmgr_send_msg == 1) {
		cfgmgr_send_msg = 0;
		info.flags |= CFGMGR_K2U_SEND_INFO_MULTICAST;
		cfgmgr_send_test_msg(&info);
	} else {
		cfgmgr_send_msg = 0;
	}

	return ret;
}

/*
 * cfgmgr_sub
 *	PPE DRV sub directory
 */
static struct ctl_table cfgmgr_sub[] = {
	{
		.procname	=	"cfgmgr_send_msg",
		.data		=	&cfgmgr_send_msg,
		.maxlen		=	sizeof(int),
		.mode		=	0644,
		.proc_handler	=	cfgmgr_test_msg_callback,
	},
	{}
};

/*
 * cfgmgr_main
 *	PPE DRV main directory
 */
static struct ctl_table cfgmgr_main[] = {
	{
		.procname	=	"cfgmgr",
		.mode		=	0555,
		.child		=	cfgmgr_sub,
	},
	{}
};

/*
 * cfgmgr_root
 *	PPE DRV root directory
 */
static struct ctl_table cfgmgr_root[] = {
	{
		.procname	=	"dpdk",
		.mode		=	0555,
		.child		=	cfgmgr_main,
	},
	{}
};

void cfgmgr_deinit_sysctl(struct cfgmgr_ctx *cmc)
{
	unregister_sysctl_table(cmc->cmc_header);
}

void cfgmgr_init_sysctl(struct cfgmgr_ctx *cmc)
{
	/*
	 * Register sysctl framework for PPE DRV
	 */
	cmc->cmc_header = register_sysctl_table(cfgmgr_root);
	if (!cmc->cmc_header) {
		cfgmgr_warn("sysctl table configuration failed");
	}
}