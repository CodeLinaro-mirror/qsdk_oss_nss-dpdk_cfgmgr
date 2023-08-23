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

/**
 * @file cfgmgr_wlan.h
 *	Config Manager definitions.
 */

#ifndef _CFGMGR_WLAN_H_
#define _CFGMGR_WLAN_H_

/*
 * cfgmgr_wifi_msg_types
 *	Message types for WIFI.
 */
enum cfgmgr_wifi_msg_types {
	CFGMGR_WIFI_MSG_TYPE_SOC_INFO_REQUEST,		/* WIFI Soc data request from DPFE */
	CFGMGR_WIFI_MSG_TYPE_SOC_INFO_RESPONSE,		/* WIFI Soc data response to DPFE */

	// WIFI_PMD_DP_SOC_INFO=0,
        // WIFI_PMD_DP_PDEV_INFO,
        // WIFI_PMD_DP_VDEV_INFO,
        // WIFI_PMD_EVT_DP_VDEV_UP,
        // WIFI_PMD_EVT_DP_VDEV_DOWN,
        // WIFI_PMD_EVT_DP_VDEV_ADD,
        // WIFI_PMD_EVT_DP_VDEV_DEL,
        // WIFI_PMD_EVT_DP_VDEV_UPDATE,
        // WIFI_PMD_EVT_DP_PEER_INFO,
        // WIFI_PMD_EVT_DP_PEER_ADD,
        // WIFI_PMD_EVT_DP_PEER_DEL,
        // WIFI_PMD_EVT_DP_PEER_UPDATE

        // WIFI_PMD_DP_SOC_INFO_REQUEST,
        // WIFI_PMD_DP_PDEV_INFO,
        // WIFI_PMD_VDEV_INFO,
        // WIFI_PMD_DP_PEER_INFO,

	CFGMGR_WIFI_MSG_TYPE_MAX,			/* Maximum WIFI message for Config Manager */
};

/*
 * cfgmgr_wifi_soc_info_request
 *
 */
struct cfgmgr_wifi_soc_info_request {
	struct cfgmgr_cmn_msg cm;
	char dev_name[16];
	uint8_t soc_id;
} __attribute__ ((aligned(sizeof(void*))));

/*
 * cfgmgr_wifi_soc_info_response
 */
struct cfgmgr_wifi_soc_info_response {
        struct cfgmgr_cmn_msg cm;
        uint8_t soc_id;
        uint8_t pdev_count;
        uint16_t vdev_count;
        uint32_t max_peers;
        uint32_t max_peer_id;
        uint8_t max_num_lmac_hw;
        uint8_t max_tcl_data_ring;
        uint8_t num_tx_comp_rings;
        uint8_t num_tcl_data_rings;
        uint32_t total_link_descs;
        uint32_t num_tx_allowed;
        uint32_t num_reg_tx_allowed;
        uint32_t num_tx_spl_allowed;
} __attribute__ ((aligned(sizeof(void*))));

/*
 * Tx APIs
 * We will control everything inside here.
 */
extern void cfgmgr_wifi_tx_msg_send(struct cfgmgr_cmn_msg *cmn, uint32_t msg_len, uint32_t msg_type, void *cb, void *cb_data);

/*
 * Rx Handlers
 */
extern void cfgmgr_wifi_rx_unregister_handler(void);
extern struct cfgmgr_ctx *cfgmgr_wifi_rx_register_handler(cfgmgr_msg_cb_type_t cb, void *cb_data);

#endif /* _CFGMGR_WLAN_H_ */
