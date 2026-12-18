/*
 * Copyright © 2025 Imagination Technologies Ltd.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GE8320_H
#define GE8320_H

#include <stdbool.h>

#include "pvr_device_info.h"

#define PVR_DEVICE_IDENT_22_V_104_18 \
   .device_id = 0x22104018, .series_name = "Rogue", \
   .public_name = "GE8320", .arch = PVR_DEVICE_ARCH_ROGUE

/* EXPERIMENTAL: copied from GE8300 22.102.54.38. Per the MediaTek DDK headers
 * the only differences are PHYS_BUS_WIDTH 36 (vs 32), NUM_ISP_IPP_PIPES 7
 * (vs 4) and no BRN 65273; none of these has a field in pvr_device_info.h.
 * Quirks/enhancements below are unverified guesses taken from GE8300. */
static const struct pvr_device_features pvr_device_features_22_V_104_18 = {
   .has_astc = true,
   .has_common_store_size_in_dwords = true,
   .has_compute = true,
   .has_compute_overlap = true,
   /* .has_gs_rta_support = true, */
   .has_ipf_creq_pf = true,
   .has_isp_max_tiles_in_flight = true,
   .has_isp_samples_per_pixel = true,
   .has_max_instances_per_pds_task = true,
   .has_max_multisample = true,
   .has_max_partitions = true,
   .has_max_usc_tasks = true,
   .has_num_clusters = true,
   .has_num_raster_pipes = true,
   .has_pbe2_in_xe = true,
   .has_pbe_filterable_f16 = true,
   .has_pbe_yuv = true,
   .has_roguexe = true,
   .has_simple_internal_parameter_format = true,
   .has_simple_internal_parameter_format_v1 = true,
   .has_simple_parameter_format_version = true,
   .has_slc_cache_line_size_bits = true,
   .has_tile_size_16x16 = true,
   .has_tile_size_x = true,
   .has_tile_size_y = true,
   .has_tpu_parallel_instances = true,
   .has_transform_feedback_query_bits = true,
   .has_unified_store_depth = true,
   .has_usc_f16sop_u8 = true,
   .has_usc_itrsmp = true,
   .has_usc_itrsmp_enhanced = true,
   .has_usc_itr_parallel_instances = true,
   .has_usc_min_output_registers_per_pix = true,
   .has_usc_slots = true,
   .has_uvs_banks = true,
   .has_uvs_pba_entries = true,
   .has_uvs_vtx_entries = true,
   .has_vdm_cam_size = true,

   .common_store_size_in_dwords = 1024U * 4U * 4U,
   .isp_max_tiles_in_flight = 4U,
   .isp_samples_per_pixel = 1U,
   .max_instances_per_pds_task = 32U,
   .max_multisample = 4U,
   .max_partitions = 10U,
   .max_usc_tasks = 104U,
   .num_clusters = 1U,
   .num_raster_pipes = 1U,
   .simple_parameter_format_version = 1U,
   .slc_cache_line_size_bits = 512U,
   .tile_size_x = 16U,
   .tile_size_y = 16U,
   .tpu_parallel_instances = 4U,
   .transform_feedback_query_bits = 32U,
   .unified_store_depth = 208U,
   .usc_itr_parallel_instances = 16U,
   .usc_min_output_registers_per_pix = 2U,
   .usc_slots = 64U,
   .uvs_banks = 4U,
   .uvs_pba_entries = 320U,
   .uvs_vtx_entries = 288U,
   .vdm_cam_size = 64U,

   .has_s8xe = true,
};

static const struct pvr_device_enhancements
   pvr_device_enhancements_22_87_104_18 = {
      .has_ern35421 = true,
      .has_ern38748 = true,
      .has_ern42307 = true,
   };

static const struct pvr_device_quirks pvr_device_quirks_22_87_104_18 = {
   .has_brn49927 = true,
   .has_brn66011 = true,
   .has_brn70165 = true,
   .has_brn74056 = true,
};

static const struct pvr_device_info pvr_device_info_22_87_104_18 = {
   .ident = {
      PVR_DEVICE_IDENT_22_V_104_18,
      .b = 22,
      .v = 87,
      .n = 104,
      .c = 18,
   },
   .features = pvr_device_features_22_V_104_18,
   .enhancements = pvr_device_enhancements_22_87_104_18,
   .quirks = pvr_device_quirks_22_87_104_18,
};

#endif /* GE8320_H */
