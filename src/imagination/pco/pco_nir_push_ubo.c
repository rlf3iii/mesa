/*
 * SPDX-License-Identifier: MIT
 */

/**
 * \file pco_nir_push_ubo.c
 *
 * \brief Preload the start of one UBO into shared registers.
 *
 * A load_ubo is a DMA from memory in every shader instance. The start of the
 * first UBO (Zink's default uniforms) is copied into the shareds once
 * per draw by the PDS descriptor program instead, like push constants are.
 */

#include "nir.h"
#include "nir_builder.h"
#include "pco.h"
#include "pco_internal.h"
#include "util/macros.h"

#define PCO_PUSH_UBO_MAX_BYTES 256u

struct push_ubo_state {
   pco_common_data *common;
   bool found;
   unsigned desc_set;
   unsigned binding;
   unsigned bytes;
   unsigned base;
};

static bool can_push(nir_intrinsic_instr *intr, struct push_ubo_state *state)
{
   if (intr->intrinsic != nir_intrinsic_load_ubo || intr->def.bit_size != 32)
      return false;

   if (nir_intrinsic_access(intr) & ACCESS_VOLATILE)
      return false;

   nir_scalar scalar = nir_scalar_resolved(intr->src[0].ssa, 0);
   if (!nir_scalar_is_intrinsic(scalar))
      return false;

   nir_intrinsic_instr *desc = nir_scalar_as_intrinsic(scalar);
   if (desc->intrinsic != nir_intrinsic_load_vulkan_descriptor)
      return false;

   nir_intrinsic_instr *res = nir_src_as_intrinsic(desc->src[0]);
   if (!res || res->intrinsic != nir_intrinsic_vulkan_resource_index ||
       !nir_src_is_const(res->src[0]) || nir_src_as_uint(res->src[0])) {
      return false;
   }

   nir_src *offset = nir_get_io_offset_src(intr);
   if (!nir_src_is_const(*offset))
      return false;

   const unsigned start = nir_src_as_uint(*offset);
   const unsigned end = start + intr->def.num_components * 4;
   if (start % 4 || end > PCO_PUSH_UBO_MAX_BYTES)
      return false;

   const unsigned desc_set = nir_intrinsic_desc_set(res);
   const unsigned binding = nir_intrinsic_binding(res);
   const pco_descriptor_set_data *set = &state->common->desc_sets[desc_set];
   if (!set->bindings || binding >= set->binding_count ||
       !set->bindings[binding].is_ubo) {
      return false;
   }

   if (state->found)
      return state->desc_set == desc_set && state->binding == binding;

   state->found = true;
   state->desc_set = desc_set;
   state->binding = binding;
   return true;
}

static bool
gather(UNUSED nir_builder *b, nir_intrinsic_instr *intr, void *cb_data)
{
   struct push_ubo_state *state = cb_data;
   if (can_push(intr, state)) {
      state->bytes = MAX2(state->bytes,
                          nir_src_as_uint(*nir_get_io_offset_src(intr)) +
                             intr->def.num_components * 4);
   }
   return false;
}

static bool rewrite(nir_builder *b, nir_intrinsic_instr *intr, void *cb_data)
{
   struct push_ubo_state *state = cb_data;
   if (!can_push(intr, state))
      return false;

   b->cursor = nir_before_instr(&intr->instr);
   const unsigned offset = nir_src_as_uint(*nir_get_io_offset_src(intr)) / 4;
   nir_def *comps[NIR_MAX_VEC_COMPONENTS];
   for (unsigned c = 0; c < intr->def.num_components; ++c)
      comps[c] = nir_load_preamble(b, 1, 32, .base = state->base + offset + c);

   nir_def_rewrite_uses(&intr->def,
                        nir_vec(b, comps, intr->def.num_components));
   nir_instr_remove(&intr->instr);
   return true;
}

/* The third component of a descriptor is a byte offset that always starts at 0
 * (see lower_load_vulkan_descriptor()): make that visible to constant folding.
 */
static bool
zero_desc_offset(nir_builder *b, nir_intrinsic_instr *intr, UNUSED void *data)
{
   if (intr->intrinsic != nir_intrinsic_load_vulkan_descriptor ||
       intr->def.num_components != 3) {
      return false;
   }

   b->cursor = nir_after_instr(&intr->instr);
   nir_def *repl = nir_vector_insert_imm(b, &intr->def, nir_imm_int(b, 0), 2);
   nir_def_rewrite_uses_after(&intr->def, repl);
   return true;
}

bool pco_nir_zero_desc_offsets(nir_shader *shader)
{
   return nir_shader_intrinsics_pass(shader,
                                     zero_desc_offset,
                                     nir_metadata_control_flow,
                                     NULL);
}

bool pco_nir_push_ubo(nir_shader *shader, pco_data *data)
{
   struct push_ubo_state state = { .common = &data->common };

   nir_shader_intrinsics_pass(shader, gather, nir_metadata_all, &state);
   if (!state.bytes)
      return false;

   data->common.shareds = ALIGN_POT(data->common.shareds, 4);
   state.base = data->common.shareds;
   data->common.push_ubo.range = (pco_range){
      .start = state.base,
      .count = state.bytes / 4,
   };
   data->common.push_ubo.desc_set = state.desc_set;
   const pco_binding_data *binding_data =
      &data->common.desc_sets[state.desc_set].bindings[state.binding];
   data->common.push_ubo.dynamic = binding_data->is_dyn_ubo;
   data->common.push_ubo.location = binding_data->ubo_location;
   data->common.shareds += state.bytes / 4;

   return nir_shader_intrinsics_pass(shader,
                                     rewrite,
                                     nir_metadata_control_flow,
                                     &state);
}
