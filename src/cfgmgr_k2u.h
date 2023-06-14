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

/*
 * cfgmgr_k2u_msg_type
 *	Message types for U2K and K2U communication.
 *
 * TODO: Make sure these Msg IDs are same in pp client and here.
 */
enum cfgmgr_k2u_msg_type {
	CFGMGR_K2U_MSG_TYPE_ACK = 17,		/* ACK Message from Userspace to Kernel */

	/*
	 * Test messages
	 */
	CFGMGR_K2U_MSG_TYPE_TEST_MSG,		/* Kernel to User unicast test message */
	CFGMGR_K2U_MSG_TYPE_TEST_LOOPBACK,	/* Kernel to User unicast test message requesting response */

	CFGMGR_K2U_MSG_TYPE_MAX,		/* Maximum number of messages */
};

#define CFGMGR_K2U_SEND_INFO_RESPONSE	0x00000001
#define CFGMGR_K2U_SEND_INFO_MULTICAST	0x00000002

/*
 * cfgmgr_send_info
 *	Information needed while sending the packet out.
 */
struct cfgmgr_send_info {
	uint32_t flags;				/* If this message is a response */
	dpdk_ptr_t resp_sock_data;		/* sock data is valid only if response */
	uint32_t pid;				/* From which PID you want to send. 0 for Kernel */
};

/*
 * cfgmgr_cmn_msg
 *	Common message control header for each message.
 *
 * Deprecated fields (May use later)
 * 	uint8_t resv;		unused
 *	uint32_t sk_fd;		socket fd, used by kernel; or *

 * #ifdef ALIGN2_16B
 * 	void *dummy;		make 32B size hdr *
 * #endif
 */
struct cfgmgr_cmn_msg {
	uint32_t pid;		/* PID of the sender process (Kernel is 0) */
	uint16_t version;	/* Message version */
	dpdk_ptr_t sock_data;	/* Socket specific info, used by kernel */
	uint16_t msg_len;	/* Next Data message length*/
	uint32_t msg_type;	/* Next header message type */
	uint32_t reserved;	/* Family ID in use for this message */

	void *cb;		/* Callback to process after receiving an ACK. */
	void *cb_data;		/* Callback to process after receiving an ACK. */
};

/*
 * cfgmgr_wifi_msg
 *	Test DPDK Message format.
 *
 * TODO: Kept this for Biswa
 */
struct cfgmgr_wifi_msg {
	struct cfgmgr_cmn_msg ccm;
} __attribute__ ((aligned(sizeof(void*))));

extern void cfgmgr_cmn_msg_init(struct cfgmgr_cmn_msg *ccm, uint16_t version, uint16_t msg_len, uint32_t msg_type, void *cb, void *cb_data);
extern int cfgmgr_k2u_msg_send(struct cfgmgr_send_info *info, void *msg, uint32_t m_size);
extern int cfgmgr_k2u_send_ack(struct cfgmgr_cmn_msg *nl_cm, char *ackmsg, int ack);

extern struct cfgmgr_ctx cmc_ctx;