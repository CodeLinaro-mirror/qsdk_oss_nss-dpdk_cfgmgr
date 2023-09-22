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
 * @file dpdk_wlan_msg_types.h
 *	Wlan cmd and event defination for dpdk
 */

#ifndef _DPDK_WLAN_MSG_TYPES_H_
#define _DPDK_WLAN_MSG_TYPES_H_

#include "cfgmgr_def.h"

#define DPDK_MAX_REO_DEST_RINGS 8
#define DPDK_MAX_TCL_DATA_RINGS 5

/*
 *  dpdk_wlan_cmd_types,
 *  Cmds are sent from wlan pmd running in user land to wlan driver
 *  running in kernel.
 */
enum dpdk_wlan_cmd_types {
	DPDK_WLAN_CMD_TYPE_INVALID,
	DPDK_WLAN_CMD_TYPE_SOC_INFO,
	DPDK_WLAN_CMD_TYPE_PDEV_INFO,
	DPDK_WLAN_CMD_TYPE_VDEV_INFO,
	DPDK_WLAN_CMD_TYPE_PEER_INFO,

	/* Add new commands before this */
	DPDK_WLAN_CMD_TYPE_MAX
};

/*
 *  dpdk_wlan_event_types,
 *  Events are sent from wlan driver running in kernel to wlan pmd.
 */
enum dpdk_wlan_event_types {
	DPDK_WLAN_EVT_TYPE_INVALID,
	DPDK_WLAN_EVT_TYPE_SOC_INFO,
	DPDK_WLAN_EVT_TYPE_PDEV_INFO,
	DPDK_WLAN_EVT_TYPE_VDEV_INFO,
	DPDK_WLAN_EVT_TYPE_PEER_INFO,
	DPDK_WLAN_EVT_TYPE_VDEV_CREATE,
	DPDK_WLAN_EVT_TYPE_VDEV_DELETE,
	DPDK_WLAN_EVT_TYPE_VDEV_UP,
	DPDK_WLAN_EVT_TYPE_VDEV_DOWN,
	DPDK_WLAN_EVT_TYPE_PEER_CREATE,
	DPDK_WLAN_EVT_TYPE_PEER_DELETE,

	/* Add new events before this */
	DPDK_WLAN_EVT_TYPE_MAX
};

enum dpdk_wlan_op_mode {
	dpdk_wlan_op_mode_unknown,
	dpdk_wlan_op_mode_ap,
	dpdk_wlan_op_mode_ibss,
	dpdk_wlan_op_mode_sta,
	dpdk_wlan_op_mode_monitor,
	dpdk_wlan_op_mode_ocb,
	dpdk_wlan_op_mode_ndi,
};

/*
 *  dpdk_wlan_soc_info_cmd
 *  Sent by wlan pmd to receive a wlan soc specific info
 */
struct dpdk_wlan_soc_info_cmd {
	struct cfgmgr_cmn_msg cmn;
	uint32_t msg_type;
	uint8_t soc_id;
} __aligned(sizeof(void *));

/*
 *  dpdk_wlan_pdev_info_cmd
 *  Sent by wlan pmd to receive a radio(in an soc) specific info
 */
struct dpdk_wlan_pdev_info_cmd {
	struct cfgmgr_cmn_msg cmn;
	uint32_t msg_type;
	uint8_t soc_id;
} __aligned(sizeof(void *));

/*
 *  dpdk_wlan_vdev_info_cmd
 *  Sent by wlan pmd to receive a wlan vdev(in an soc) specific info
 */
struct dpdk_wlan_vdev_info_cmd {
	struct cfgmgr_cmn_msg cmn;
	uint32_t msg_type;
	uint8_t soc_id;
} __aligned(sizeof(void *));

/*
 *  dpdk_wlan_vdev_info_cmd
 *  Sent by wlan pmd to receive a wlan peer(connected to a given wlan vdev in
 *  an soc) specific info
 */
struct dpdk_wlan_peer_info_cmd {
	struct cfgmgr_cmn_msg cmn;
	uint32_t msg_type;
	uint8_t soc_id;
} __aligned(sizeof(void *));

/*
 *  ring_hp_tp_offset
 *  a SRNG head pointer and tail pointer offset in pcie reg. space
 */
struct ring_hp_tp_offset {
	uint32_t hp_addr;
	uint32_t tp_addr;
} __aligned(sizeof(void *));

/*
 *  dpdk_wlan_soc_info_event
 *  Sent by wlan driver in response to a soc info cmd.
 */
struct dpdk_wlan_soc_info_event {
	struct cfgmgr_cmn_msg cmn;
	uint32_t msg_type;
	uint8_t soc_id;
	uint8_t pdev_count;
	uint16_t vdev_count;
	uint32_t max_peers;
	uint32_t max_peer_id;
	uint8_t num_tx_comp_rings;
	uint8_t num_tcl_data_rings;
	uint8_t num_reo_dest_rings;
	uint32_t total_link_descs;
	uint32_t num_tx_allowed;
	uint32_t num_reg_tx_allowed;
	uint32_t num_tx_spl_allowed;
	struct ring_hp_tp_offset tcl_data_rings[DPDK_MAX_TCL_DATA_RINGS];
	struct ring_hp_tp_offset tx_comp_ring[DPDK_MAX_TCL_DATA_RINGS];
	struct ring_hp_tp_offset reo_dest_ring[DPDK_MAX_REO_DEST_RINGS];
	struct ring_hp_tp_offset rx_refill_buf_ring;
	struct ring_hp_tp_offset reo_exception_ring;
	struct ring_hp_tp_offset rx_rel_ring;
	struct ring_hp_tp_offset reo_reinject_ring;
} __aligned(sizeof(void *));

/*
 *  dpdk_wlan_pdev_info_event
 *  Sent by wlan driver in response to a pdev info cmd.
 */
struct dpdk_wlan_pdev_info {
	uint8_t pdev_id;
	uint8_t lmac_id;
	uint8_t vdev_count;
	int32_t tx_descs_max;
	uint32_t rx_decap_mode;
	uint32_t num_tx_allowed;
	uint32_t num_reg_tx_allowed;
	uint32_t num_tx_spl_allowed;
} __aligned(sizeof(void *));

struct dpdk_wlan_pdev_info_event {
	struct cfgmgr_cmn_msg cmn;
	uint32_t msg_type;
	uint8_t soc_id;
	uint8_t pdev_count;
	struct dpdk_wlan_pdev_info pdev_info[];
} __aligned(sizeof(void *));

/*
 *  dpdk_wlan_vdev_info_event
 *  Sent by wlan driver in response to a vdev info cmd.
 */
struct dpdk_wlan_vdev_info {
	uint8_t vdev_id;
	uint8_t pdev_id;
	uint8_t lmac_id;
	uint8_t bank_id;
	uint8_t opmode;
	uint8_t mac_addr[6];
	uint32_t mesh_vdev;
	uint32_t num_peers;
	uint16_t bss_ast_hash;
	uint16_t bss_ast_idx;
};

struct dpdk_wlan_vdev_info_event {
	struct cfgmgr_cmn_msg cmn;
	uint32_t msg_type;
	uint8_t soc_id;
	uint8_t vdev_count;
	struct dpdk_wlan_vdev_info vdev_info[];
} __aligned(sizeof(void *));

/*
 *  dpdk_wlan_peer_info_event
 *  Sent by wlan driver in response to a peer info cmd.
 */
struct dpdk_wlan_peer_info {
	uint16_t peer_id;
	uint8_t vdev_id;
	uint8_t soc_id;
	uint8_t mac_addr[8];
	uint16_t ast_idx;
	uint16_t ast_hash;
} __aligned(sizeof(void *));

struct dpdk_wlan_peer_info_event {
	struct cfgmgr_cmn_msg cmn;
	uint32_t msg_type;
	bool more_msg;
	uint8_t soc_id;
	struct dpdk_wlan_peer_info peer_info[];
} __aligned(sizeof(void *));

#endif /* _DPDK_WLAN_MSG_TYPES_H_ */
