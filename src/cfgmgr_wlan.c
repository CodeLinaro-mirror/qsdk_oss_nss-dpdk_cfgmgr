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

#include "cfgmgr_base.h"

/*
 * cfgmgr_wifi_doit_handler()
 *	WIFI rx message handler for all WIFI messages.
 */
static int cfgmgr_wifi_doit_handler(struct sk_buff *skb, struct genl_info *info)
{
	struct cfgmgr_ctx *cmc = &cmc_ctx;
	struct cfgmgr_cmn_msg *cmn;
	cfgmgr_msg_cb_type_t cb;
	void *cb_data = NULL;
	uint32_t msg_type;

	/*
	 * extract the message payload
	 */
	cmn = cfgmgr_base_get_msg(cmc, cmc->family, info);
	if (!cmn) {
		cfgmgr_error("%px: msg is not CFGMGR_INTERFACE_WIFI\n", cmc);
		return -EINVAL;
	}

	msg_type = cfgmgr_base_cmn_msg_get_msg_type(cmn);
	if (msg_type < CFGMGR_WIFI_MSG_TYPE_SOC_INFO_REQUEST && msg_type >= CFGMGR_WIFI_MSG_TYPE_MAX) {
		cfgmgr_error("%px: Invalid message %u received\n", cmc, msg_type);
		return -EINVAL;
	}

	/*
	 * Not handling responses as of now.
	 * Add a check here if this is a response.
	 * Based on whether it is a response, you will call the callback (Lets see).
	 */
	cb = cfgmgr_base_get_msg_cb(cmc, CFGMGR_INTERFACE_WIFI);
	cb_data = cfgmgr_base_get_msg_cb_data(cmc, CFGMGR_INTERFACE_WIFI);
	if (!cb) {
		cfgmgr_trace("%px: cb is NULL. Cannot raise a callback for interface %d", cmc, CFGMGR_INTERFACE_WIFI);
		return 0;
	}

	cb(cmn, (void *)cb_data);
	return 0;
	// If a message needs a response, we will invoke that response from here.
}

/*
 * cfgmgr_wifi_tx_msg_send()
 *	Initialize message for WIFI.
 */
void cfgmgr_wifi_tx_msg_send(struct cfgmgr_cmn_msg *cmn, uint32_t msg_len, uint32_t msg_type, void *cb, void *cb_data)
{

}

/*
 * cfgmgr_wifi_rx_unregister_handler
 *	Register a callback for any received WIFI message.
 */
void cfgmgr_wifi_rx_unregister_handler()
{
	struct cfgmgr_ctx *cmc = cfgmgr_base_get_ctx();
	cfgmgr_status_t status;

	status = cfgmgr_unregister_msg_handler(cmc, CFGMGR_INTERFACE_WIFI);
	if (status != CFGMGR_STATUS_SUCCESS) {
		cfgmgr_error("%px: Unable to register message handler for wifi\n", cmc);
		return;
	}
}
EXPORT_SYMBOL(cfgmgr_wifi_rx_unregister_handler);

/*
 * cfgmgr_wifi_rx_register_handler
 *	Register a callback for any received WIFI message.
 */
struct cfgmgr_ctx *cfgmgr_wifi_rx_register_handler(cfgmgr_msg_cb_type_t cb, void *cb_data)
{
	struct cfgmgr_ctx *cmc = cfgmgr_base_get_ctx();
	cfgmgr_status_t status;

	status = cfgmgr_register_msg_handler(cmc, CFGMGR_INTERFACE_WIFI, cb, cb_data);
	if (status != CFGMGR_STATUS_SUCCESS) {
		cfgmgr_error("%px: Unable to register message handler for wifi\n", cmc);
		return NULL;
	}

	return cmc;
}
EXPORT_SYMBOL(cfgmgr_wifi_rx_register_handler);

/*
 * cfgmgr_wifi_init()
 *	This function initializes the WIFI sub module in the Config Manager.
 */
void cfgmgr_wlan_init(struct cfgmgr_ctx *cmc, uint32_t ifnum)
{
	cfgmgr_register_doit(cmc, ifnum, cfgmgr_wifi_doit_handler);
}